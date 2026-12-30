/* knock.c - a reader that calls after a while (knock.h). */

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "knock.h"
#include "lwip/etharp.h"
#include "lwip/prot/ethernet.h"
#include "lwip/prot/etharp.h"
#include "lwip/prot/iana.h"
#include "lwip/prot/ip.h"
#include "lwip/prot/ip4.h"
#include "lwip/prot/tcp.h"
#include "lwip/ip4_addr.h"
#include "lwip/sys.h"

/* A device not heard for this long is said to call "after N s", in ms. */
#define QUIET_MS 60000u
/* A connection made later than this after its first call is said, in ms. */
#define SLOW_MS 400u
/* The devices remembered: when each was heard, and its last call. */
#define KNOCKERS 8

/* A device on the network that calls the panel. */
typedef struct {
    /* Its address (0: the place is free). */
    u32_t ip;
    /* When a packet of its came last. */
    u32_t heard;
    /* The call it makes: its port, when it came first, how often it came. */
    u16_t port;
    u16_t times;
    u32_t first;
} knocker_t;

/* The devices. */
static knocker_t knockers[KNOCKERS];
/* The port looked at (0: none yet). */
static u16_t the_port;

void knock_port(u16_t port) {
    the_port = port;
}

/* The device of that address; make: the one longest silent gives its place. */
static knocker_t *knocker(u32_t ip, bool make) {
    knocker_t *oldest = &knockers[0];
    u32_t now = sys_now();
    for (int i = 0; i < KNOCKERS; i++) {
        if (knockers[i].ip == ip)
            return &knockers[i];
        if (oldest->ip != 0 && (knockers[i].ip == 0 || now - knockers[i].heard > now - oldest->heard))
            oldest = &knockers[i];
    }
    if (!make)
        return NULL;
    memset(oldest, 0, sizeof *oldest);
    oldest->ip = ip;
    return oldest;
}

/* lwIP told a device's hardware address as if the device had answered the question
   lwIP would have asked: an ARP answer made here and given to lwIP's own etharp_input,
   which keeps it and forgets it as any other. */
static void teach(struct netif *inp, const ip4_addr_t *ip, const struct eth_addr *mac) {
    struct pbuf *p = pbuf_alloc(PBUF_RAW, SIZEOF_ETHARP_HDR, PBUF_RAM);
    if (!p)
        return;
    struct etharp_hdr *h = (struct etharp_hdr *)p->payload;
    h->hwtype = PP_HTONS(LWIP_IANA_HWTYPE_ETHERNET);
    h->proto = PP_HTONS(ETHTYPE_IP);
    h->hwlen = ETH_HWADDR_LEN;
    h->protolen = sizeof(ip4_addr_t);
    h->opcode = PP_HTONS(ARP_REPLY);
    SMEMCPY(&h->shwaddr, mac, ETH_HWADDR_LEN);
    SMEMCPY(&h->dhwaddr, inp->hwaddr, ETH_HWADDR_LEN);
    IPADDR_WORDALIGNED_COPY_FROM_IP4_ADDR_T(&h->sipaddr, ip);
    IPADDR_WORDALIGNED_COPY_FROM_IP4_ADDR_T(&h->dipaddr, netif_ip4_addr(inp));
    etharp_input(p, inp);                /* frees p */
}

int knock_ip4_input(struct pbuf *p, struct netif *inp) {
    /* a TCP packet, whole headers, for this panel, to the port, from this network */
    if (the_port == 0 || p->len < IP_HLEN + TCP_HLEN)
        return 0;
    const struct ip_hdr *ip = (const struct ip_hdr *)p->payload;
    if (IPH_V(ip) != 4 || IPH_PROTO(ip) != IP_PROTO_TCP || (IPH_OFFSET(ip) & PP_HTONS(IP_OFFMASK)) != 0)
        return 0;
    u16_t head = IPH_HL_BYTES(ip);
    if (head < IP_HLEN || p->len < head + TCP_HLEN)
        return 0;
    const struct tcp_hdr *tcp = (const struct tcp_hdr *)((const u8_t *)p->payload + head);
    ip4_addr_t from, to;
    ip4_addr_copy(from, ip->src);
    ip4_addr_copy(to, ip->dest);
    if (tcp->dest != lwip_htons(the_port) || !ip4_addr_eq(&to, netif_ip4_addr(inp)) ||
        !ip4_addr_net_eq(&from, netif_ip4_addr(inp), netif_ip4_netmask(inp)) || ip4_addr_eq(&from, &to))
        return 0;

    u32_t now = sys_now();
    bool call = (TCPH_FLAGS(tcp) & (TCP_SYN | TCP_ACK)) == TCP_SYN;
    knocker_t *k = knocker(ip4_addr_get_u32(&from), call);
    if (!k)
        return 0;
    if (!call) {
        k->heard = now;
        return 0;
    }

    /* the frame's own header is still before the packet: whose hardware it came from */
    const struct eth_hdr *eth = (const struct eth_hdr *)((const u8_t *)p->payload - SIZEOF_ETH_HDR);
    struct eth_addr *kept = NULL;
    const ip4_addr_t *kept_ip = NULL;
    bool known = etharp_find_addr(inp, &from, &kept, &kept_ip) >= 0;
    if ((eth->src.addr[0] & 1) == 0 && (!known || memcmp(kept, &eth->src, ETH_HWADDR_LEN) != 0)) {
        struct eth_addr mac;
        SMEMCPY(&mac, &eth->src, ETH_HWADDR_LEN);
        teach(inp, &from, &mac);
    }

    u16_t port = lwip_ntohs(tcp->src);
    if (k->times && k->port == port && now - k->first < QUIET_MS) {
        k->times++;                      /* it had no answer, and calls again */
    } else {
        if (k->heard == 0 || now - k->heard > QUIET_MS) {
            if (k->heard)
                printf("link: %s calls after %lu s - lwIP %s\n", ip4addr_ntoa(&from), (unsigned long)((now - k->heard) / 1000u),
                       known ? "knew where it is" : "had forgotten where it is: told by its call");
            else
                printf("link: %s calls for the first time - lwIP %s\n", ip4addr_ntoa(&from),
                       known ? "knew where it is" : "did not know where it is: told by its call");
        }
        k->port = port;
        k->times = 1;
        k->first = now;
    }
    k->heard = now ? now : 1;
    return 0;
}

void knock_made(const ip_addr_t *addr, u16_t port) {
    knocker_t *k = knocker(ip4_addr_get_u32(ip_2_ip4(addr)), false);
    if (!k || k->port != port || !k->times)
        return;
    u32_t ms = sys_now() - k->first;
    if (k->times > 1 || ms > SLOW_MS)
        printf("link: %s was answered late - %u calls, its connection made %lu ms after the first\n",
               ip4addr_ntoa(ip_2_ip4(addr)), k->times, (unsigned long)ms);
    k->times = 0;
}
