/* lwIP's settings for the timing test: no RTOS (the poll architecture),
   and a send window large enough that the WiFi, not lwIP, is the limit. */
#ifndef LWIPOPTS_H
#define LWIPOPTS_H

/* No operating system: lwIP is run from the main loop. */
#define NO_SYS                      1
/* No BSD sockets (they need an OS). */
#define LWIP_SOCKET                 0
/* No netconn API (it needs an OS). */
#define LWIP_NETCONN                0
/* lwIP's own heap, not malloc. */
#define MEM_LIBC_MALLOC             0
/* Words are 4 bytes on the Cortex-M33. */
#define MEM_ALIGNMENT               4
/* lwIP's heap: outgoing packets are copied into it (TX_SINGLE_PBUF -
   below: with it every tcp_write copies), and held there until
   acknowledged. */
#define MEM_SIZE                    (48 * 1024)
/* Packet buffers for what comes in. */
#define PBUF_POOL_SIZE              24
/* TCP segments queued at once: at least TCP_SND_QUEUELEN. */
#define MEMP_NUM_TCP_SEG            64
/* pbufs that point at data instead of holding a copy: one each segment
   written without TCP_WRITE_FLAG_COPY - the memory test's pattern and,
   since delivery 19, a book's card buffers (lwIP's own default is 16,
   fewer than the 16 segments of TCP_SND_BUF plus a reply's). */
#define MEMP_NUM_PBUF               32
/* TCP connections at a time: the test's, the link's server (4), a
   pairing step's, and those still closing (delivery 15). */
#define MEMP_NUM_TCP_PCB            12
/* UDP pcbs: DHCP, DNS, the link's announcements (delivery 15) and SNTP
   (delivery 30), and the setup's two servers (delivery 68). */
#define MEMP_NUM_UDP_PCB            9
/* Pending ARP packets. */
#define MEMP_NUM_ARP_QUEUE          10
/* A hook of ours in lwIP: a call from a device whose hardware address was forgotten
   tells it itself (delivery 121; knock.h). */
#define LWIP_HOOK_FILENAME          "knock.h"
/* IPv4 only. */
#define LWIP_IPV4                   1
/* TCP: the test itself. */
#define LWIP_TCP                    1
/* UDP: DHCP and DNS. */
#define LWIP_UDP                    1
/* ARP. */
#define LWIP_ARP                    1
/* Ethernet framing (WiFi looks like it to lwIP). */
#define LWIP_ETHERNET               1
/* Pings answered. */
#define LWIP_ICMP                   1
/* Raw API. */
#define LWIP_RAW                    1
/* An address by DHCP. */
#define LWIP_DHCP                   1
/* No address-conflict probe before DHCP's answer is taken (faster up). */
#define LWIP_DHCP_DOES_ACD_CHECK    0
/* The same for the older option name. */
#define DHCP_DOES_ARP_CHECK         0
/* Names looked up. */
#define LWIP_DNS                    1
/* Keepalives on TCP. */
#define LWIP_TCP_KEEPALIVE          1
/* The interface's status and link changes reported. */
#define LWIP_NETIF_STATUS_CALLBACK  1
/* The same for the link. */
#define LWIP_NETIF_LINK_CALLBACK    1
/* The board's name given to DHCP. */
#define LWIP_NETIF_HOSTNAME         1
/* Each outgoing packet made one buffer, so EVERY tcp_write copies its
   data into the heap whatever its flags (lwIP's tcp_out.c: "Always copy
   to try to create single pbufs for TX") - delivery 19's sending
   without the copy did nothing while this is 1. The cyw43 driver does
   NOT need it: it copies each packet into its own buffer for the SPI
   anyway, pieces and all (cyw43_ll.c, pbuf_copy_partial) - the comment
   here said otherwise until delivery 25. 1 by default; 0 to try
   (delivery 25), from the command line (CMakeLists.txt's option):
     cmake -S . -B build-nocopy ... -DSPEEDTEST_NO_COPY=ON
   - then a book and the memory test are sent from where they lie, and
   the heap holds only the packets' headers. */
#ifndef SPEEDTEST_TX_SINGLE_PBUF
#define SPEEDTEST_TX_SINGLE_PBUF    1
#endif
/* The setting itself. */
#define LWIP_NETIF_TX_SINGLE_PBUF   SPEEDTEST_TX_SINGLE_PBUF
/* Checksums by lwIP's fastest algorithm. */
#define LWIP_CHKSUM_ALGORITHM       3
/* A full Ethernet-sized segment. */
#define TCP_MSS                     1460
/* The receive window. */
#define TCP_WND                     (8 * TCP_MSS)
/* TCP'S CLOCK IS OURS, SO IT CAN BE CHANGED WHILE THE BOARD RUNS (delivery
   64, the owner 2026-12-18 23:15: a test that needs other firmware needs
   the panel moved, and is no test). lwIP counts its waits in steps
   (TCP_SLOW_INTERVAL; tcp.c only divides by it, so a variable will do):
   main.c's tcp_step_ms, set by /resend/N, 100 at the start (delivery 63;
   lwIP's own is 500). What was neither acknowledged nor shown missing by a
   later packet is sent again after three steps at least, doubled each time
   for the same data (notes/spike.md 30). */
extern unsigned int tcp_step_ms;
/* A step, in ms: main.c's tcp_clock calls tcp_tmr twice in each. */
#define TCP_SLOW_INTERVAL           ((u32_t)tcp_step_ms)
/* lwIP's own timer calls tcp_tmr too, at a time fixed when it is compiled
   (a table in its timeouts.c): put out of the way, once an hour. */
#define TCP_TMR_INTERVAL            3600000
/* The send buffer: 16 segments in flight before an ACK is needed. */
#define TCP_SND_BUF                 (16 * TCP_MSS)
/* Segments the send buffer may be split into. */
#define TCP_SND_QUEUELEN            ((4 * (TCP_SND_BUF) + (TCP_MSS - 1)) / (TCP_MSS))
/* THE TIME BY NTP (delivery 30): lwIP's SNTP client asks pool.ntp.org
   (by DNS) at once after the WiFi is joined, then each hour; the time it
   gets goes to picopanel_time_set (main.c), which keeps it (clock.c). */
#define SNTP_SERVER_DNS             1
/* No random wait before the first ask. */
#define SNTP_STARTUP_DELAY          0
/* Asked again every hour (lwIP's default, written down). */
#define SNTP_UPDATE_DELAY           3600000
/* main.c's: the time, seconds since 1970 and microseconds. */
void picopanel_time_set(unsigned long secs, unsigned long us);
/* lwIP's SNTP hands the time it got to main.c. */
#define SNTP_SET_SYSTEM_TIME_US(secs, us) picopanel_time_set((secs), (us))
/* lwIP's timers: its own, one for SNTP and one for TCP's clock (main.c). */
#define MEMP_NUM_SYS_TIMEOUT        (LWIP_NUM_SYS_TIMEOUT_INTERNAL + 2)

/* Statistics: only TCP's and the heap's (delivery 25 - their out-of-
   memory counts colour the speed graph); the rest off. */
#define LWIP_STATS                  1
/* TCP's counts (memerr). */
#define TCP_STATS                   1
/* The heap's counts (err: an allocation that failed). */
#define MEM_STATS                   1
/* Not counted. */
#define LINK_STATS                  0
/* Not counted. */
#define ETHARP_STATS                0
/* Not counted. */
#define IP_STATS                    0
/* Not counted. */
#define IPFRAG_STATS                0
/* Not counted. */
#define ICMP_STATS                  0
/* Not counted. */
#define IGMP_STATS                  0
/* Not counted. */
#define UDP_STATS                   0
/* Not counted. */
#define MEMP_STATS                  0
/* Not counted. */
#define SYS_STATS                   0
/* No statistics printed. */
#define LWIP_STATS_DISPLAY          0
/* No debug output. */
#define LWIP_DEBUG                  0

/* On the Presto (SCREEN_PRESTO, from CMakeLists.txt) the screen's picture
   takes 450 KB of SRAM: lwIP's heap and pools go to PSRAM, as in
   Pimoroni's MicroPython for the Presto (their board header) - a third
   of the speed lost (notes/spike.md 4). So since delivery 12 the Presto
   is built with PRESTO_LWIP_SRAM: lwIP stays in SRAM, the picture is
   240 x 240, and this is not used. */
#if defined(SCREEN_PRESTO) && SCREEN_PRESTO && !(defined(PRESTO_LWIP_SRAM) && PRESTO_LWIP_SRAM)
/* lwIP's memory (heap, pools) placed in PSRAM; set up by lwIP at start. */
#define LWIP_DECLARE_MEMORY_ALIGNED(variable_name, size) \
    __attribute__((section(".psram_uninitialised.lwip"), aligned(4))) \
    uint8_t variable_name[LWIP_MEM_ALIGN_BUFFER(size)]
#endif

#endif
