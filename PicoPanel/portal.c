/* portal.c - DHCP, DNS and the setup's page on the panel's own hotspot
   (portal.h). NOT product code.

   Written here rather than taken from pico-examples (delivery 68): its DHCP
   server prints each phone's address and name - /log is read by anyone on
   the house's network -, and leaves a phone that asks for the address it had
   elsewhere without an answer; its DNS server answers a question for an IPv6
   address with an IPv4 one. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lwip/ip4_addr.h"
#include "lwip/pbuf.h"
#include "lwip/tcp.h"
#include "lwip/udp.h"

#include "portal.h"
#include "clock.h"
#include "factory.h"
#include "portal_page.h"
#include "version.h"

/* Bytes of a HTTP path kept, its closing NUL included. */
#define PATH_LEN 32
/* Bytes of a line of a request kept, its closing NUL included: the rest of
   a longer one is passed over. */
#define LINE_LEN 80
/* Bytes of what a page's form may send. */
#define BODY_LEN 560
/* HTTP connections at a time: a browser opens several, some of them for
   nothing. */
#define HTTP_CONNS 6
/* A connection that stands still this long is given up, in ms. */
#define HTTP_QUIET_MS 15000u
/* Bytes of an answer made here (the longest: the networks, 16 of 32
   characters in hex, and 8 kept). */
#define ANSWER_LEN 2200
/* Addresses given out: PORTAL_ADDRESS's network, .16 and up. */
#define LEASES 8
/* The last number of the first of them. */
#define LEASE_FIRST 16
/* How long an address is given for, in s. */
#define LEASE_S 3600u

/* How the name begins that Android asks whether it is online
   (connectivitycheck.gstatic.com; some makers have their own). Not the path:
   Chrome asks for /generate_204 on every system. */
#define ANDROID_ASKS "connectivitycheck."

/* Where a HTTP connection is. */
typedef enum {
    /* Its request's lines are coming. */
    HTTP_LINES = 0,
    /* What a form sent is coming. */
    HTTP_BODY,
    /* The answer is going. */
    HTTP_ANSWER
} http_step_t;

/* A HTTP connection. */
typedef struct {
    /* lwIP's connection (NULL: this place is free). */
    struct tcp_pcb *pcb;
    /* Where it is. */
    http_step_t step;
    /* When something last came or went, in ms. */
    uint32_t moved_ms;
    /* Lines of the request seen. */
    int lines;
    /* The line coming. */
    char line[LINE_LEN];
    /* Bytes of it so far (those past LINE_LEN not counted). */
    size_t line_len;
    /* The path asked for, without its query. */
    char path[PATH_LEN];
    /* POST, not GET. */
    bool post;
    /* Asked of another name than this board's address: to be redirected. */
    bool elsewhere;
    /* Asked of the name Android asks whether it is online. */
    bool android;
    /* Bytes the form says it sends. */
    size_t body_len;
    /* What is being sent: the page, in flash. */
    const char *out;
    /* Bytes of it not yet given to lwIP. */
    size_t out_left;
} http_t;

/* Everything the portal needs while it runs: taken at portal_start, given
   back at portal_stop. */
typedef struct {
    /* The hotspot's interface. */
    struct netif *ap;
    /* This panel's tag. */
    char tag[PORTAL_TAG_LEN];
    /* What the scans see (setup.c's). */
    const portal_nets_t *nets;
    /* The DHCP server's port. */
    struct udp_pcb *dhcp;
    /* The DNS server's port. */
    struct udp_pcb *dns;
    /* The HTTP server's port. */
    struct tcp_pcb *http;
    /* The connections. */
    http_t conn[HTTP_CONNS];
    /* What a form sent - one at a time. */
    char body[BODY_LEN];
    /* Bytes of it so far. */
    size_t body_have;
    /* The connection it comes on (NULL: none). */
    http_t *body_of;
    /* An answer made here: whole in lwIP before the next one is made. */
    char answer[ANSWER_LEN];
    /* The hardware address each address was given to (all 0: free). */
    uint8_t lease_mac[LEASES][6];
    /* When each was last given, in ms. */
    uint32_t lease_ms[LEASES];
    /* Where the setup is. */
    portal_state_t state;
    /* Why it failed, or the address on the house's network. */
    char text[40];
    /* A network is to be joined: join holds it. */
    bool join_due;
    /* What the page asked for. */
    portal_join_t join;
    /* A scan is asked for. */
    bool scan_due;
    /* The factory reset is asked for (delivery 77). */
    bool reset_due;
    /* A network is to be forgotten ("" : none). */
    char forget[STORE_SSID_LEN];
    /* Times an address was given. */
    unsigned phones;
    /* The page knows that the panel joined. */
    bool told;
    /* The device's own "am I online?" was answered - said in the log once, as
       the next two: how far a phone came (delivery 72). */
    bool said_check;
    /* It was Android's. */
    bool android;
    /* The page was sent, by its address alone. */
    bool said_page;
    /* The page was sent, by the second code. */
    bool said_code;
} portal_t;

/* The portal while it runs (NULL: it does not). */
static portal_t *P;

/* ---- DHCP ----------------------------------------------------------------- */

/* Bytes of a DHCP message before its options, the magic number included. */
#define DHCP_HEAD 240
/* Bytes of an answer: the 300 that the oldest clients expect. */
#define DHCP_ANSWER 300
/* The client asks who gives addresses. */
#define DHCP_DISCOVER 1
/* An address is offered. */
#define DHCP_OFFER 2
/* The client takes one. */
#define DHCP_REQUEST 3
/* It is given. */
#define DHCP_ACK 5
/* It is not to be had: the client is to begin again. */
#define DHCP_NAK 6

/* A message's option code: where its length byte is, or 0 when it has none
   of at least min bytes. */
static u16_t dhcp_option(const struct pbuf *p, uint8_t code, int min) {
    u16_t at = DHCP_HEAD;
    while (at + 1 < p->tot_len) {
        uint8_t c = pbuf_get_at(p, at);
        if (c == 255)
            break;
        if (c == 0) {                    /* padding: one byte */
            at++;
            continue;
        }
        u16_t len = pbuf_get_at(p, (u16_t)(at + 1));
        if (at + 2 + len > p->tot_len)
            break;
        if (c == code)
            return len >= min ? (u16_t)(at + 1) : 0;
        at = (u16_t)(at + 2 + len);
    }
    return 0;
}

/* The place of a hardware address among the leases: its own; else a free
   one, else the one given longest ago. */
static int lease_of(const uint8_t *mac) {
    static const uint8_t none[6];
    int oldest = 0, unused = -1;
    uint32_t now = portal_now_ms();
    for (int i = 0; i < LEASES; i++) {
        if (memcmp(P->lease_mac[i], mac, 6) == 0)
            return i;
        if (unused < 0 && memcmp(P->lease_mac[i], none, 6) == 0)
            unused = i;
        if (now - P->lease_ms[i] > now - P->lease_ms[oldest])
            oldest = i;
    }
    return unused >= 0 ? unused : oldest;
}

/* Puts an option of four bytes at o; returns where the next one goes. */
static uint8_t *dhcp_put4(uint8_t *o, uint8_t code, const void *four) {
    o[0] = code;
    o[1] = 4;
    memcpy(o + 2, four, 4);
    return o + 6;
}

/* lwIP: a DHCP message on the hotspot. */
static void on_dhcp(void *arg, struct udp_pcb *pcb, struct pbuf *p, const ip_addr_t *from, u16_t port) {
    (void)arg;
    (void)from;
    (void)port;
    struct pbuf *q = NULL;
    uint8_t head[DHCP_HEAD - 192];       /* its fields, and the magic number */
    static const uint8_t magic[4] = {99, 130, 83, 99};
    if (p->tot_len <= DHCP_HEAD || pbuf_copy_partial(p, head, 44, 0) != 44 || head[0] != 1 || head[2] != 6)
        goto done;
    pbuf_copy_partial(p, head + 44, 4, DHCP_HEAD - 4);
    u16_t type_at = dhcp_option(p, 53, 1);
    if (memcmp(head + 44, magic, 4) != 0 || type_at == 0)
        goto done;
    uint8_t type = pbuf_get_at(p, (u16_t)(type_at + 1));
    uint8_t mine[4], mask[4] = {255, 255, 255, 0};
    memcpy(mine, netif_ip4_addr(P->ap), 4);
    const uint8_t *mac = head + 28;
    int i = lease_of(mac);
    uint8_t give[4] = {mine[0], mine[1], mine[2], (uint8_t)(LEASE_FIRST + i)};
    uint8_t say;
    if (type == DHCP_DISCOVER) {
        say = DHCP_OFFER;
    } else if (type == DHCP_REQUEST) {
        uint8_t want[4];
        u16_t at = dhcp_option(p, 54, 4);
        if (at != 0) {                   /* another server's offer taken: not ours to answer */
            pbuf_copy_partial(p, want, 4, (u16_t)(at + 1));
            if (memcmp(want, mine, 4) != 0)
                goto done;
        }
        memcpy(want, head + 12, 4);      /* renewing: the address it has */
        at = dhcp_option(p, 50, 4);
        if (at != 0)
            pbuf_copy_partial(p, want, 4, (u16_t)(at + 1));
        say = memcmp(want, give, 4) == 0 ? DHCP_ACK : DHCP_NAK;
    } else {
        goto done;
    }
    q = pbuf_alloc(PBUF_TRANSPORT, DHCP_ANSWER, PBUF_RAM);
    if (q == NULL)
        goto done;
    uint8_t *m = q->payload;
    memset(m, 0, DHCP_ANSWER);
    m[0] = 2;                            /* an answer */
    m[1] = head[1];
    m[2] = 6;
    memcpy(m + 4, head + 4, 4);          /* the client's number for the exchange */
    memcpy(m + 10, head + 10, 2);        /* its flags */
    memcpy(m + 28, head + 28, 16);       /* its hardware address */
    memcpy(m + DHCP_HEAD - 4, magic, 4);
    uint8_t *o = m + DHCP_HEAD;
    *o++ = 53;
    *o++ = 1;
    *o++ = say;
    o = dhcp_put4(o, 54, mine);
    if (say != DHCP_NAK) {
        uint32_t secs = lwip_htonl(LEASE_S);
        memcpy(m + 16, give, 4);
        memcpy(P->lease_mac[i], mac, 6);
        P->lease_ms[i] = portal_now_ms();
        o = dhcp_put4(o, 51, &secs);
        o = dhcp_put4(o, 1, mask);
        o = dhcp_put4(o, 3, mine);       /* the way out: none, but a portal is looked for through it */
        o = dhcp_put4(o, 6, mine);       /* names: on_dns */
        if (say == DHCP_ACK)
            P->phones++;
    }
    *o = 255;
    udp_sendto_if(pcb, q, IP_ADDR_BROADCAST, 68, P->ap);
done:
    if (q)
        pbuf_free(q);
    pbuf_free(p);
}

/* ---- DNS ------------------------------------------------------------------ */

/* Bytes of a DNS message's head. */
#define DNS_HEAD 12
/* Bytes of the one answer: the name by its place, A, IN, how long, an
   address. */
#define DNS_A 16

/* The names that are said not to exist: Apple's private relay, which would
   otherwise be tried first - their documented way for a network to say it is
   not to be had here. */
static const char *const dns_none[] = {"mask.icloud.com", "mask-h2.icloud.com"};

/* Whether the question's name, at DNS_HEAD, is name (dots between its
   parts; capitals or not). */
static bool dns_is(const struct pbuf *p, const char *name) {
    u16_t at = DNS_HEAD;
    while (*name) {
        size_t part = strcspn(name, ".");
        if (pbuf_get_at(p, at++) != part)
            return false;
        for (; part > 0; part--, name++, at++)
            if ((pbuf_get_at(p, at) | 0x20) != (*name | 0x20))
                return false;
        if (*name == '.')
            name++;
    }
    return pbuf_get_at(p, at) == 0;
}

/* lwIP: a name is asked for on the hotspot: this board's address, whatever
   the name - and nothing for another kind than an IPv4 address. */
static void on_dns(void *arg, struct udp_pcb *pcb, struct pbuf *p, const ip_addr_t *from, u16_t port) {
    (void)arg;
    struct pbuf *q = NULL;
    /* one plain question */
    if (p->tot_len < DNS_HEAD + 5 || (pbuf_get_at(p, 2) & 0xF8) != 0 || pbuf_get_at(p, 4) != 0 ||
        pbuf_get_at(p, 5) != 1)
        goto done;
    u16_t at = DNS_HEAD;
    for (;;) {                           /* over the name */
        int len = pbuf_try_get_at(p, at);
        if (len < 0 || len > 63 || at > DNS_HEAD + 255)
            goto done;
        at = (u16_t)(at + 1 + len);
        if (len == 0)
            break;
    }
    if (at + 4 > p->tot_len)
        goto done;
    int kind = pbuf_get_at(p, at) << 8 | pbuf_get_at(p, (u16_t)(at + 1));
    at = (u16_t)(at + 4);                /* the question's end */
    bool none = false;
    for (size_t i = 0; i < sizeof dns_none / sizeof dns_none[0]; i++)
        none = none || dns_is(p, dns_none[i]);
    bool give = !none && (kind == 1 || kind == 255);
    q = pbuf_alloc(PBUF_TRANSPORT, (u16_t)(at + (give ? DNS_A : 0)), PBUF_RAM);
    if (q == NULL)
        goto done;
    uint8_t *m = q->payload;
    pbuf_copy_partial(p, m, at, 0);
    m[2] = (uint8_t)(0x84 | (m[2] & 1)); /* an answer, with authority; "recursion wanted" as asked */
    m[3] = (uint8_t)(0x80 | (none ? 3 : 0));
    memset(m + 6, 0, 6);
    if (give) {
        static const uint8_t a[DNS_A - 4] = {0xC0, DNS_HEAD, 0, 1, 0, 1, 0, 0, 0, 5, 0, 4};   /* for 5 s */
        m[7] = 1;
        memcpy(m + at, a, sizeof a);
        memcpy(m + at + sizeof a, netif_ip4_addr(P->ap), 4);
    }
    udp_sendto_if(pcb, q, from, port, P->ap);
done:
    if (q)
        pbuf_free(q);
    pbuf_free(p);
}

/* ---- HTTP: the answers ---------------------------------------------------- */

/* Takes a connection's place away from lwIP and frees it. */
static void http_free(http_t *c) {
    if (P->body_of == c)
        P->body_of = NULL;
    if (c->pcb) {
        tcp_arg(c->pcb, NULL);
        tcp_recv(c->pcb, NULL);
        tcp_sent(c->pcb, NULL);
        tcp_err(c->pcb, NULL);
    }
    memset(c, 0, sizeof *c);
}

/* Drops a connection. ERR_ABRT, for lwIP's callbacks to give back. */
static err_t http_abort(http_t *c) {
    struct tcp_pcb *pcb = c->pcb;
    http_free(c);
    tcp_abort(pcb);
    return ERR_ABRT;
}

/* Gives lwIP what it has room for; when all is given, closes - what is given
   still goes out, and the browser has the length to know it is whole. */
static err_t http_pump(http_t *c) {
    while (c->out_left > 0) {
        size_t n = tcp_sndbuf(c->pcb);
        if (n > c->out_left)
            n = c->out_left;
        if (n > 2 * TCP_MSS)
            n = 2 * TCP_MSS;
        if (n == 0 || tcp_write(c->pcb, c->out, (u16_t)n, n < c->out_left ? TCP_WRITE_FLAG_MORE : 0) != ERR_OK)
            break;                       /* on_http_sent or portal_poll goes on */
        c->out += n;
        c->out_left -= n;
    }
    tcp_output(c->pcb);
    if (c->out_left > 0)
        return ERR_OK;
    struct tcp_pcb *pcb = c->pcb;
    http_free(c);
    if (tcp_close(pcb) != ERR_OK) {
        tcp_abort(pcb);
        return ERR_ABRT;
    }
    return ERR_OK;
}

/* Sends an answer: status, its type, then body (len bytes) - kept: it stays
   as it is until sent (the page, in flash); else all of it is in lwIP when
   this returns, or the connection is dropped. more: header lines besides. */
static err_t http_send(http_t *c, const char *status, const char *type, const char *more, const char *body,
                       size_t len, bool kept) {
    char head[260];
    int n = snprintf(head, sizeof head,
                     "HTTP/1.1 %s\r\nContent-Type: %s; charset=utf-8\r\nContent-Length: %u\r\n"
                     "Cache-Control: no-store\r\n%sConnection: close\r\n\r\n",
                     status, type, (unsigned)len, more);
    c->step = HTTP_ANSWER;
    if (n <= 0 || n >= (int)sizeof head ||
        tcp_write(c->pcb, head, (u16_t)n, TCP_WRITE_FLAG_COPY | TCP_WRITE_FLAG_MORE) != ERR_OK)
        return http_abort(c);
    if (!kept) {
        if (len > 0 && tcp_write(c->pcb, body, (u16_t)len, TCP_WRITE_FLAG_COPY) != ERR_OK)
            return http_abort(c);
        len = 0;
    }
    c->out = body;
    c->out_left = len;
    return http_pump(c);
}

/* Sends a short page made here: title, then text. */
static err_t http_note(http_t *c, const char *status, const char *more, const char *title, const char *text) {
    int n = snprintf(P->answer, sizeof P->answer,
                     "<!doctype html><meta name=viewport content=\"width=device-width\"><title>%s</title>"
                     "<body style=\"font:18px/1.5 system-ui,sans-serif;margin:2em;background:#101d38;"
                     "color:#f7efdd\"><h1 style=\"font-size:1.3em\">%s</h1><p>%s</p>",
                     title, title, text);
    return http_send(c, status, "text/html", more, P->answer, (size_t)n, false);
}

/* Sends what was made in P->answer as JSON. */
static err_t http_json(http_t *c, const char *status, int n) {
    return http_send(c, status, "application/json", "", P->answer, (size_t)n, false);
}

/* Says no to a form: why, for the page to show. */
static err_t http_no(http_t *c, const char *status, const char *why) {
    return http_json(c, status, snprintf(P->answer, sizeof P->answer, "{\"why\":\"%s\"}", why));
}

/* Adds text to P->answer at n as hex digits between quotes: a network's name
   is bytes, not always text. Returns the new n. */
static int put_hex(int n, const char *text) {
    char *a = P->answer;
    a[n++] = '"';
    for (; *text; text++)
        n += snprintf(a + n, 3, "%02x", (unsigned char)*text);
    a[n++] = '"';
    return n;
}

/* /nets: the networks seen, [name in hex, signal, locked], and the names
   kept. */
static err_t http_nets(http_t *c) {
    char *a = P->answer;
    int n = snprintf(a, ANSWER_LEN, "{\"nets\":[");
    _Static_assert(ANSWER_LEN > 40 + PORTAL_NETS * (2 * STORE_SSID_LEN + 12) + STORE_NETS * (2 * STORE_SSID_LEN + 2),
                   "the longest list of networks does not fit");
    for (int i = 0; i < P->nets->n; i++) {
        const portal_net_t *net = &P->nets->net[i];
        n += snprintf(a + n, 3, i ? ",[" : "[");
        n = put_hex(n, net->ssid);
        n += snprintf(a + n, 12, ",%d,%d]", net->rssi, net->locked);
    }
    n += snprintf(a + n, 16, "],\"known\":[");
    for (int i = 0; i < store_count(); i++) {
        if (i)
            a[n++] = ',';
        n = put_hex(n, store_net(i)->ssid);
    }
    n += snprintf(a + n, 16, "],\"scan\":%d}", P->scan_due);
    return http_json(c, "200 OK", n);
}

/* /state: which panel, where the setup is, why or the address. */
static err_t http_state(http_t *c) {
    int n = snprintf(P->answer, sizeof P->answer,
                     "{\"panel\":\"" PORTAL_SSID_HEAD "%s\",\"state\":%d,\"text\":\"%s\",\"build\":%d}", P->tag,
                     (int)P->state, P->text, PICOPANEL_BUILD);
    if (P->state == PORTAL_JOINED)
        P->told = true;
    return http_json(c, "200 OK", n);
}

/* ---- HTTP: the forms ------------------------------------------------------ */

/* A hex digit's value, or -1. */
static int hex_digit(char c) {
    if (c >= '0' && c <= '9')
        return c - '0';
    if ((c | 0x20) >= 'a' && (c | 0x20) <= 'f')
        return (c | 0x20) - 'a' + 10;
    return -1;
}

/* What a form sent as name=value, copied as it came into out (cap bytes).
   False when there is none, or it does not fit. */
static bool form_text(const char *name, char *out, size_t cap) {
    size_t len = strlen(name);
    out[0] = '\0';
    for (const char *s = P->body; s; s = strchr(s, '&')) {
        if (*s == '&')
            s++;
        if (strncmp(s, name, len) != 0 || s[len] != '=')
            continue;
        s += len + 1;
        size_t n = strcspn(s, "&");
        if (n >= cap)
            return false;
        memcpy(out, s, n);
        out[n] = '\0';
        return true;
    }
    return false;
}

/* As form_text, for a value sent as hex digits: its bytes. False too when it
   holds a 0 or is not hex. */
static bool form_hex(const char *name, char *out, size_t cap) {
    char hex[2 * STORE_PASS_LEN];
    out[0] = '\0';
    if (!form_text(name, hex, sizeof hex))
        return false;
    size_t n = strlen(hex);
    if (n % 2 || n / 2 >= cap)
        return false;
    for (size_t i = 0; i < n; i += 2) {
        int hi = hex_digit(hex[i]), lo = hex_digit(hex[i + 1]);
        if (hi < 0 || lo < 0 || (hi | lo) == 0) {
            out[0] = '\0';
            return false;
        }
        out[i / 2] = (char)(hi << 4 | lo);
    }
    out[n / 2] = '\0';
    return true;
}

/* /join: checked, then left for setup.c. */
static err_t http_join(http_t *c) {
    portal_join_t *j = &P->join;
    if (P->state == PORTAL_JOINING || P->state == PORTAL_JOINED || P->join_due)
        return http_no(c, "409 Conflict", "The panel is joining a network already");
    if (P->state == PORTAL_RESETTING)
        return http_no(c, "409 Conflict", "The panel is being reset");
    memset(j, 0, sizeof *j);
    if (!form_hex("ssid", j->ssid, sizeof j->ssid) || !j->ssid[0])
        return http_no(c, "400 Bad Request", "Choose a network first");
    char zone[3 * STORE_ZONE_LEN];
    size_t pass_len = 0;
    bool good = form_hex("pass", j->pass, sizeof j->pass);
    for (; good && j->pass[pass_len]; pass_len++)
        good = j->pass[pass_len] >= ' ' && j->pass[pass_len] <= '~';
    if (!good || (pass_len > 0 && pass_len < 8)) {
        memset(j->pass, 0, sizeof j->pass);
        return http_no(c, "400 Bad Request", "A WiFi password has 8 to 63 plain characters");
    }
    /* the zone: sent with %XX for a byte, taken only when clock.c reads it */
    clock_tz_t tz;
    if (form_text("zone", zone, sizeof zone)) {
        char *to = zone;
        for (const char *s = zone; *s; s++) {
            int hi, lo;
            if (*s == '%' && (hi = hex_digit(s[1])) >= 0 && (lo = hex_digit(s[2])) >= 0) {
                *to++ = (char)(hi << 4 | lo);
                s += 2;
            } else {
                *to++ = *s;
            }
        }
        *to = '\0';
        if (strlen(zone) < sizeof j->zone && clock_tz_parse(zone, &tz))
            strcpy(j->zone, zone);
    }
    char typed[4];
    j->typed = form_text("typed", typed, sizeof typed) && typed[0] == '1';
    form_text("nick", j->nick, sizeof j->nick);   /* too long: left as it is */
    P->join_due = true;
    P->state = PORTAL_JOINING;           /* at once: the page asks next */
    P->text[0] = '\0';
    return http_json(c, "200 OK", snprintf(P->answer, sizeof P->answer, "{}"));
}

/* Answers a form, now that all of it is in P->body. */
static err_t http_form(http_t *c) {
    P->body[P->body_have] = '\0';
    err_t err;
    if (strcmp(c->path, "/join") == 0) {
        err = http_join(c);
    } else if (strcmp(c->path, "/scan") == 0) {
        P->scan_due = true;
        err = http_json(c, "200 OK", snprintf(P->answer, sizeof P->answer, "{}"));
    } else if (strcmp(c->path, "/forget") == 0) {
        char ssid[STORE_SSID_LEN];
        if (P->state == PORTAL_JOINING || P->state == PORTAL_JOINED || !form_hex("ssid", ssid, sizeof ssid))
            return http_no(c, "409 Conflict", "Not now - try again in a moment");
        memcpy(P->forget, ssid, sizeof ssid);
        err = http_json(c, "200 OK", snprintf(P->answer, sizeof P->answer, "{}"));
    } else if (strcmp(c->path, "/factory-reset") == 0) {
        /* no code asked: who is on the hotspot read its password off the
           panel's screen (delivery 77) */
        const char *why = P->state == PORTAL_JOINING || P->state == PORTAL_JOINED || P->join_due
                              ? "Not now - try again in a moment"
                          : P->state == PORTAL_RESETTING ? "The panel is being reset" : factory_refused();
        if (why) {
            err = http_no(c, "409 Conflict", why);
        } else {
            P->reset_due = true;
            P->state = PORTAL_RESETTING;
            P->text[0] = '\0';
            err = http_json(c, "200 OK", snprintf(P->answer, sizeof P->answer, "{}"));
        }
    } else {
        err = http_no(c, "404 Not Found", "Nothing here");
    }
    memset(P->body, 0, sizeof P->body);  /* a password was in it */
    return err;
}

/* Answers a request whose lines are all in. */
static err_t http_answer(http_t *c) {
    if (c->post && !c->elsewhere) {
        if (c->body_len >= BODY_LEN)
            return http_no(c, "413 Content Too Large", "Too long");
        if (P->body_of)
            return http_no(c, "503 Service Unavailable", "Busy - try again");
        P->body_of = c;
        P->body_have = 0;
        c->step = HTTP_BODY;
        return c->body_len == 0 ? http_form(c) : ERR_OK;
    }
    if (c->elsewhere && (!P->said_check || (c->android && !P->android))) {
        P->said_check = true;
        P->android = c->android;
        printf("setup: the device asks whether it is online%s - sent to the page\n",
               c->android ? " (an Android one)" : "");
    }
    if (c->elsewhere)                    /* "am I online?", or any other address */
        return http_note(c, "302 Found", "Location: http://" PORTAL_ADDRESS "/\r\n", "PicoPanel",
                         "<a style=\"color:#ffbe28\" href=\"http://" PORTAL_ADDRESS "/\">Set up the WiFi</a>");
    if (strcmp(c->path, "/state") == 0)
        return http_state(c);
    if (strcmp(c->path, "/nets") == 0)
        return http_nets(c);
    /* the page; also at /TAG, the second code on the screen */
    bool code = strcmp(c->path + 1, P->tag) == 0;
    if (strcmp(c->path, "/") == 0 || code) {
        bool *said = code ? &P->said_code : &P->said_page;
        if (!*said)
            printf("setup: the page is opened%s\n", code ? " - by the second code" : "");
        *said = true;
        return http_send(c, "200 OK", "text/html", "", portal_page, sizeof portal_page - 1, true);
    }
    /* another panel's code read by a phone still on this one (the owner
       2026-12-19 00:30: "the QR code defines which to look at") */
    if (strlen(c->path) == PORTAL_TAG_LEN && strspn(c->path + 1, "0123456789ABCDEF") == PORTAL_TAG_LEN - 1) {
        char text[200];
        snprintf(text, sizeof text,
                 "That code is on <b>" PORTAL_SSID_HEAD "%s</b>, but this phone is joined to "
                 "<b>" PORTAL_SSID_HEAD "%s</b>. Scan the other panel's first code to join it.",
                 c->path + 1, P->tag);
        return http_note(c, "404 Not Found", "", "The other panel", text);
    }
    return http_note(c, "404 Not Found", "", "Nothing here", "Look at http://" PORTAL_ADDRESS "/");
}

/* ---- HTTP: the requests --------------------------------------------------- */

/* Takes in a line of a request: its first, or one of the two headers that
   matter. */
static void http_line(http_t *c) {
    c->line[c->line_len] = '\0';
    if (c->lines++ == 0) {
        c->post = strncmp(c->line, "POST ", 5) == 0;
        const char *s = strchr(c->line, ' ');
        size_t n = s ? strcspn(s + 1, " ?#") : 0;
        if (n > 0 && n < sizeof c->path)
            memcpy(c->path, s + 1, n);
        else
            strcpy(c->path, "/?");       /* too long, or none: nothing here */
        return;
    }
    if (strncasecmp(c->line, "Content-Length:", 15) == 0) {
        c->body_len = strtoul(c->line + 15, NULL, 10);
    } else if (strncasecmp(c->line, "Host:", 5) == 0) {
        const char *s = c->line + 5 + strspn(c->line + 5, " ");
        size_t n = strlen(PORTAL_ADDRESS);
        c->elsewhere = strncmp(s, PORTAL_ADDRESS, n) != 0 || (s[n] != '\0' && s[n] != ':' && s[n] != ' ');
        c->android = strncasecmp(s, ANDROID_ASKS, strlen(ANDROID_ASKS)) == 0;
    }
}

/* lwIP: bytes of a request, or its end (p NULL). */
static err_t on_http_recv(void *arg, struct tcp_pcb *pcb, struct pbuf *p, err_t err) {
    http_t *c = arg;
    if (p == NULL) {
        http_free(c);
        if (tcp_close(pcb) != ERR_OK) {
            tcp_abort(pcb);
            return ERR_ABRT;
        }
        return ERR_OK;
    }
    if (err != ERR_OK) {
        pbuf_free(p);
        return ERR_OK;
    }
    c->moved_ms = portal_now_ms();
    tcp_recved(pcb, p->tot_len);         /* all of it taken: tcp_close then ends in good order */
    bool ask = false;                    /* the request is whole */
    for (u16_t i = 0; i < p->tot_len && !ask; i++) {
        char ch = (char)pbuf_get_at(p, i);
        if (c->step == HTTP_BODY) {
            P->body[P->body_have++] = ch;
            ask = P->body_have >= c->body_len;
        } else if (c->step == HTTP_LINES) {
            if (ch != '\n') {
                if (ch != '\r' && c->line_len < sizeof c->line - 1)
                    c->line[c->line_len++] = ch;
                continue;
            }
            if (c->line_len > 0 || c->lines == 0) {
                http_line(c);
                c->line_len = 0;
                continue;
            }
            err_t r = http_answer(c);    /* the blank line: answered, or its body is to come */
            if (c->step != HTTP_BODY || c->pcb != pcb) {
                pbuf_free(p);
                return r;
            }
        }
    }
    pbuf_free(p);
    return ask ? http_form(c) : ERR_OK;
}

/* lwIP: the browser has some of an answer. */
static err_t on_http_sent(void *arg, struct tcp_pcb *pcb, u16_t len) {
    (void)pcb;
    (void)len;
    http_t *c = arg;
    c->moved_ms = portal_now_ms();
    return c->step == HTTP_ANSWER ? http_pump(c) : ERR_OK;
}

/* lwIP: a connection is gone; its pcb is freed. */
static void on_http_err(void *arg, err_t err) {
    (void)err;
    http_t *c = arg;
    c->pcb = NULL;
    http_free(c);
}

/* lwIP: a browser connects. With every place taken, the one that has stood
   still longest with nothing asked makes room. */
static err_t on_http_accept(void *arg, struct tcp_pcb *pcb, err_t err) {
    (void)arg;
    if (err != ERR_OK || pcb == NULL || P == NULL)
        return ERR_VAL;
    http_t *c = NULL, *idle = NULL;
    uint32_t now = portal_now_ms();
    for (int i = 0; i < HTTP_CONNS; i++) {
        http_t *k = &P->conn[i];
        if (k->pcb == NULL)
            c = k;
        else if (k->lines == 0 && (idle == NULL || now - k->moved_ms > now - idle->moved_ms))
            idle = k;
    }
    if (c == NULL && idle != NULL) {
        http_abort(idle);
        c = idle;
    }
    if (c == NULL) {
        tcp_abort(pcb);
        return ERR_ABRT;
    }
    c->pcb = pcb;
    c->moved_ms = now;
    tcp_arg(pcb, c);
    tcp_recv(pcb, on_http_recv);
    tcp_sent(pcb, on_http_sent);
    tcp_err(pcb, on_http_err);
    return ERR_OK;
}

/* ---- start, stop, poll ---------------------------------------------------- */

/* A UDP port on the hotspot's interface alone, or NULL. */
static struct udp_pcb *udp_on(struct netif *ap, u16_t port, udp_recv_fn fn) {
    struct udp_pcb *pcb = udp_new();
    if (pcb == NULL)
        return NULL;
    udp_bind_netif(pcb, ap);
    if (udp_bind(pcb, IP_ADDR_ANY, port) != ERR_OK) {
        udp_remove(pcb);
        return NULL;
    }
    udp_recv(pcb, fn, NULL);
    return pcb;
}

/* Starts the servers (portal.h). */
bool portal_start(struct netif *ap, const char *tag, const portal_nets_t *nets) {
    portal_stop();
    P = calloc(1, sizeof *P);
    if (P == NULL)
        return false;
    P->ap = ap;
    P->nets = nets;
    snprintf(P->tag, sizeof P->tag, "%s", tag);
    P->dhcp = udp_on(ap, 67, on_dhcp);
    P->dns = udp_on(ap, 53, on_dns);
    struct tcp_pcb *pcb = tcp_new();
    if (pcb != NULL) {
        tcp_bind_netif(pcb, ap);
        if (tcp_bind(pcb, IP_ADDR_ANY, 80) == ERR_OK)
            P->http = tcp_listen_with_backlog(pcb, HTTP_CONNS);
        if (P->http == NULL)
            tcp_close(pcb);
    }
    if (P->dhcp == NULL || P->dns == NULL || P->http == NULL) {
        portal_stop();
        return false;
    }
    tcp_accept(P->http, on_http_accept);
    return true;
}

/* Stops them (portal.h). */
void portal_stop(void) {
    if (P == NULL)
        return;
    for (int i = 0; i < HTTP_CONNS; i++)
        if (P->conn[i].pcb)
            http_abort(&P->conn[i]);
    if (P->http)
        tcp_close(P->http);
    if (P->dns)
        udp_remove(P->dns);
    if (P->dhcp)
        udp_remove(P->dhcp);
    memset(P, 0, sizeof *P);             /* a password may be in it */
    free(P);
    P = NULL;
}

/* Looks after the connections (portal.h). */
void portal_poll(void) {
    if (P == NULL)
        return;
    uint32_t now = portal_now_ms();
    for (int i = 0; i < HTTP_CONNS; i++) {
        http_t *c = &P->conn[i];
        if (c->pcb == NULL)
            continue;
        if (now - c->moved_ms >= HTTP_QUIET_MS)
            http_abort(c);
        else if (c->step == HTTP_ANSWER && c->out_left > 0 && tcp_sndqueuelen(c->pcb) == 0)
            http_pump(c);                /* lwIP was short of memory, and nothing is on its way to say so */
    }
}

/* Where the setup is (portal.h). */
void portal_say(portal_state_t state, const char *text) {
    if (P == NULL)
        return;
    P->state = state;
    snprintf(P->text, sizeof P->text, "%s", text);
}

/* A network to be joined (portal.h). */
bool portal_take_join(portal_join_t *out) {
    if (P == NULL || !P->join_due)
        return false;
    *out = P->join;
    memset(&P->join, 0, sizeof P->join);
    P->join_due = false;
    return true;
}

/* A scan to be made (portal.h). The page's "scan" stays 1 until it is
   done: it takes some seconds (delivery 71). */
bool portal_wants_scan(void) {
    return P && P->scan_due;
}

/* It is done (portal.h). */
void portal_scanned(void) {
    if (P)
        P->scan_due = false;
}

/* A network to be forgotten (portal.h). */
bool portal_take_forget(char *ssid) {
    if (P == NULL || !P->forget[0])
        return false;
    memcpy(ssid, P->forget, sizeof P->forget);
    P->forget[0] = '\0';
    return true;
}

/* Something waits (portal.h). */
bool portal_asked(void) {
    return P && (P->join_due || P->reset_due || P->forget[0]);
}

/* The factory reset (portal.h). */
bool portal_take_reset(void) {
    if (P == NULL || !P->reset_due)
        return false;
    P->reset_due = false;
    return true;
}

/* An Android device (portal.h). */
bool portal_android(void) {
    return P && P->android;
}

/* It has gone (portal.h). */
void portal_gone(void) {
    if (P)
        P->android = P->said_check = P->said_page = P->said_code = false;
}

/* Addresses given (portal.h). */
unsigned portal_phones(void) {
    return P ? P->phones : 0;
}

/* The page knows (portal.h). */
bool portal_told(void) {
    return P && P->told;
}
