/* knock.h - A READER THAT CALLS AFTER A WHILE (delivery 121; notes/spike.md 72).

   Two readers on two TVs (ReaderTizen, ReaderRoku) had no answer from a panel for
   the first 5 to 11 s when it had been left alone for some minutes, while its
   announcements came to them all the time. The panel's log had nothing of it.

   lwIP forgets a device's hardware address 5 minutes after it learnt it
   (ARP_MAXAGE). The next call from that device cannot be answered until the panel
   has asked the whole network "who is 192.168.1.75" and heard the answer - a
   broadcast over the WiFi, which nobody sends again when it is lost, but lwIP a
   second later. The call itself had the address in it. So it is taken from there.

   And what came is said in the log, so that a silence can be told from a call that
   never got here. */

#ifndef KNOCK_H
#define KNOCK_H

#include "lwip/pbuf.h"
#include "lwip/netif.h"
#include "lwip/ip_addr.h"

/* lwIP's hook: each IPv4 packet, before anything is done with it (lwipopts.h's
   LWIP_HOOK_FILENAME). Gives 0: the packet goes on as ever. */
int knock_ip4_input(struct pbuf *p, struct netif *inp);
/* The hook, by the name lwIP looks for. */
#define LWIP_HOOK_IP4_INPUT(pbuf, input_netif) knock_ip4_input((pbuf), (input_netif))

/* Whose first calls are looked at: those to this TCP port. */
void knock_port(u16_t port);

/* A connection was made (link.c's on_accept): said in the log when it was long in
   coming, or its caller had to call again. */
void knock_made(const ip_addr_t *addr, u16_t port);

#endif
