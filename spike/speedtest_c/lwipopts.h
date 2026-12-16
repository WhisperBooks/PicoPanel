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
/* lwIP's heap: outgoing packets are copied into it (TX_SINGLE_PBUF). */
#define MEM_SIZE                    (48 * 1024)
/* Packet buffers for what comes in. */
#define PBUF_POOL_SIZE              24
/* TCP segments queued at once: at least TCP_SND_QUEUELEN. */
#define MEMP_NUM_TCP_SEG            64
/* TCP connections at a time: the test's, the link's server (4), a
   pairing step's, and those still closing (delivery 15). */
#define MEMP_NUM_TCP_PCB            12
/* UDP pcbs: DHCP, DNS and the link's announcements (delivery 15). */
#define MEMP_NUM_UDP_PCB            6
/* Pending ARP packets. */
#define MEMP_NUM_ARP_QUEUE          10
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
/* The cyw43 driver wants each outgoing packet in one buffer. */
#define LWIP_NETIF_TX_SINGLE_PBUF   1
/* Checksums by lwIP's fastest algorithm. */
#define LWIP_CHKSUM_ALGORITHM       3
/* A full Ethernet-sized segment. */
#define TCP_MSS                     1460
/* The receive window. */
#define TCP_WND                     (8 * TCP_MSS)
/* The send buffer: 16 segments in flight before an ACK is needed. */
#define TCP_SND_BUF                 (16 * TCP_MSS)
/* Segments the send buffer may be split into. */
#define TCP_SND_QUEUELEN            ((4 * (TCP_SND_BUF) + (TCP_MSS - 1)) / (TCP_MSS))
/* No statistics. */
#define LWIP_STATS                  0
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
