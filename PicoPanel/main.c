/* PicoPanel - the panel's firmware (notes/spike.md). NOT product code.
   It began as "speedtest", the WiFi timing in C, in spike/speedtest_c; named
   for what it is in delivery 104 (the owner 2026-12-20 21:06: "The app is in a
   folder called spike and the code is speedtest_c - it should be PicoPanel").
   The timings are still here.

   The same test as spike/speedtest.py: joins the WiFi, listens on port
   8000, and answers GET /N with N MB of bytes from memory (not the card),
   so the WiFi alone is timed. The time is from the answer's first byte
   given to lwIP to its last byte acknowledged by the reader, and printed
   on USB serial with the signal's strength. One connection at a time.

   THE SCREEN (deliveries 06 - 09, notes/spike.md 3.2, 7, 8): started at
   power-on, showing the address; a word after the number sets what it
   does from that timing on (screen.h). On the Presto:
     /64/off    not fed at all, dark (delivery 04's C test)
     /64/still  480 x 480 from SRAM, fed every frame, one picture
     /64/draw   the same, redrawn by core 1 as fast as it goes
     /64/half   240 x 240 from SRAM, doubled, redrawn as draw
   /64 alone keeps the last mode (still at power-on); /draw alone is 64 MB
   in draw. Core 1 does all of the screen's work; core 0 sends.

   THE RESTOUCH (delivery 09): the Plus 2 W and Pico 2 W builds drive
   the ResTouch 3.5's screen, whose panel keeps its own picture:
     /64/off    the backlight off, nothing sent
     /64/still  one picture sent, then nothing
     /64/draw   the whole picture drawn and sent over SPI again and again
   (no half). On a bare board the same goes out on pins with nothing on
   them - harmless, and off is then delivery 04's test.

   THE PRESTO'S MEMORY (delivery 07): its picture takes 450 KB of the 512
   KB of SRAM, so there lwIP's buffers are in PSRAM (lwipopts.h) and the
   bytes sent repeat every 8 KB, not 64 KB. The other boards are as in
   delivery 04. SINCE DELIVERY 12 the Presto's build keeps lwIP in SRAM
   and the picture 240 x 240 in every mode (PRESTO_LWIP_SRAM): lwIP in
   PSRAM had cost a third of the speed (notes/spike.md 4).

   THE CARD (delivery 12, the Presto): /N/read reads N MB of the card's
   biggest file on the board (the card alone), /N/card sends them (card
   and WiFi) - card.h, notes/spike.md 9.

   THE LINK (delivery 15, the Presto): it is a BookManager to readers on
   ports 47820 / 47821 (link.h). Pairing from the PC on this port:
   /readers lists the readers heard, /pair/N asks reader N for a code,
   /code/NNNNNN sends the code it shows.

   THE WIFI (delivery 68): the networks known are in the board's flash, set
   from a phone by the panel's own hotspot (setup.h) when none of them can
   be joined; /setup restarts the board into it - notes/spike.md 13.

   THE TOUCH PANEL (delivery 80): /touch tries it out (touchtest.h), /touch/aim
   calibrates the ResTouch's again, /touch/stop ends it.

   HOW BRIGHT (delivery 87): /brightness says it, /brightness/N sets it, 1 to
   100; kept in the board's flash.

   THE FACTORY RESET (delivery 77): /factory-reset puts a code on the panel's
   screen, /factory-reset/NNNN with it does it (factory.h); on the setup's
   page too.

   NEW FIRMWARE OVER THE WIFI (delivery 85): PUT /update/KEY with
   PicoPanel.bin (update.h); /update says what runs.

   HOW SOON LOST DATA IS SENT AGAIN (delivery 64): /resend says TCP's step,
   /resend/N sets it to N ms until a restart - notes/spike.md 31.

   On Windows, in PowerShell (curl.exe, not curl):
     curl.exe -o NUL -w "%{speed_download} B/s`n" http://IP:8000/64/draw */

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "pico/stdlib.h"
#include "pico/stdio_usb.h"
#include "pico/stdio/driver.h"
#include "tusb.h"
#include "pico/cyw43_arch.h"
#include "hardware/clocks.h"
#include "hardware/watchdog.h"
#include "hardware/structs/scb.h"
#include "hardware/sync.h"
#include "lwip/tcp.h"
#include "lwip/netif.h"
#include "lwip/ip4_addr.h"
#include "lwip/stats.h"
#include "lwip/timeouts.h"
#include "lwip/priv/tcp_priv.h"
#include "lwip/apps/sntp.h"

#include "version.h"
#include "screen.h"
#include "clock.h"
#if SCREEN_PRESTO || SCREEN_RESTOUCH
#include "setup.h"
#include "store.h"
#include "touchtest.h"
#endif

/* 1 for the Presto's build (CMakeLists.txt), else 0. */
#ifndef SCREEN_PRESTO
#define SCREEN_PRESTO 0
#endif
/* 1 for the builds of the W boards that sit on the ResTouch, else 0. */
#ifndef SCREEN_RESTOUCH
#define SCREEN_RESTOUCH 0
#endif
/* 1 when the build has a screen (screen.h), else 0. */
#define SCREEN (SCREEN_PRESTO || SCREEN_RESTOUCH)
/* 1 in the Presto's build since delivery 12 (lwIP in SRAM, the picture
   240 x 240), else 0. */
#ifndef PRESTO_LWIP_SRAM
#define PRESTO_LWIP_SRAM 0
#endif
/* 1 when lwIP's buffers are in PSRAM (lwipopts.h): the Presto's
   build. */
#define LWIP_IN_PSRAM (SCREEN_PRESTO && !PRESTO_LWIP_SRAM)

#if LWIP_IN_PSRAM
#include "hardware/psram.h"
#endif

/* 1 when the build reads the SD card (every board's since delivery 47,
   CMakeLists.txt). */
#ifndef CARD
#define CARD 0
#endif
#if CARD
#include "pico/rand.h"
#include "pico/aon_timer.h"
#include "card.h"
#include "cardlib.h"
#include "catalog.h"
#include "link.h"
#include "sqlport.h"
#if SCREEN
#include "factory.h"
#include "count.h"
#include "home.h"
#include "menu.h"
#include "touch.h"
#include "update.h"
#endif
#endif

/* 1 when the build has the home screen (home.h; delivery 98): a screen and
   a card - both boards'. */
#define HOME (SCREEN && CARD)

/* The port listened on. */
#define PORT 8000
/* A connection (this port's, the link's) with nothing come in or
   acknowledged for this long is given up, in ms (delivery 35). */
#define STALL_MS 30000u
/* The bytes sent repeat every CHUNK bytes: 8 KB (the Presto's since
   delivery 11, every board's since delivery 47 - the W boards' 64 KB
   did not fit beside the card's ring, the link and SQLite). lwIP
   points at them, a segment (1460 bytes) at a time, so the size does
   not change the speed. */
#define CHUNK (8 * 1024)
/* The most that may be asked for, in MB. */
#define MAX_MB 2048
/* What is sent when the address names no number, in MB. */
#define DEFAULT_MB 64

/* The modes' names in an address, in screen_mode_t's order. */
static const char *const mode_names[SCREEN_MODES] = {"off", "still", "draw", "half"};

/* Where an answer's bytes come from (the address's word; delivery 12). */
typedef enum {
    /* The pattern in memory: the WiFi alone timed. */
    SRC_MEMORY = 0,
    /* The card's biggest file, sent: the card and the WiFi timed. */
    SRC_CARD,
    /* The card's biggest file read on the board and thrown away: the
       card alone timed; a line of text is the answer. */
    SRC_READ,
    /* The same through core 1's read-ahead (delivery 16): the ring's own
       speed, no WiFi - what a link download can get from the card. */
    SRC_STREAM,
    /* /grab (delivery 22): the screen's picture as a BMP file. */
    SRC_GRAB,
    /* /log (delivery 28): the serial port's last lines. */
    SRC_LOG,
    /* PUT /update/KEY (delivery 85): new firmware coming IN - total its
       bytes, queued those here. */
    SRC_UPDATE
} source_t;

/* The bytes sent: i & 0xFF, as speedtest.py. Static, so lwIP may point
   at them instead of copying them (tcp_write without the copy flag). */
static uint8_t pattern[CHUNK];

/* The one connection being answered. */
typedef struct {
    /* lwIP's connection; NULL when none. */
    struct tcp_pcb *pcb;
    /* The request as it came in, up to its empty line. */
    char req[512];
    /* Bytes in req. */
    size_t req_len;
    /* The answer has begun. */
    bool started;
    /* The answer is a refusal (an unknown mode): closed once it is
       acknowledged, nothing timed. */
    bool refused;
    /* MB asked for. */
    uint32_t mb;
    /* Bytes of the header (of the refusal, when refused). */
    uint32_t header_len;
    /* Bytes of the body. */
    uint64_t total;
    /* Body bytes given to tcp_write. */
    uint64_t queued;
    /* Bytes (header and body) the reader has acknowledged. */
    uint64_t acked;
    /* When the header was given to lwIP. */
    absolute_time_t t0;
    /* The screen's pictures drawn when the timing began. */
    uint32_t drawn0;
    /* The screen's frames fed when the timing began. */
    uint32_t fed0;
    /* Where the body comes from. */
    source_t source;
    /* SRC_CARD: the card's bytes read and not yet given to lwIP. */
    const uint8_t *data;
    /* SRC_CARD: how many of them there are. */
    int avail;
    /* When bytes last came in or were acknowledged, in ms (delivery 35:
       still for STALL_MS, the connection is given up). */
    uint32_t moved_ms;
    /* The memory test was held to GRAB_IN_FLIGHT beside a link book for
       some of its time (delivery 49) - its speed not the WiFi's own. */
    bool gentle;
    /* This connection started the card's stream (/N/card) - only then is
       the stream its own to stop or to give buffers back to (delivery
       51: a refused /N/card stopped a link book's stream). */
    bool stream_mine;
    /* Which connection this is: on_accept's count (delivery 51 - a
       pairing step's answer goes only to the connection that asked). */
    uint32_t serial;
    /* WHERE A TIMING'S TIME WENT (delivery 64), for its "waits:" line.
       When bytes were last acknowledged, in ms (0: the timing not begun). */
    uint32_t acked_ms;
    /* Times nothing was acknowledged for SILENT_MS or more. */
    uint32_t silences;
    /* Those times together, in ms. */
    uint32_t silent_ms;
    /* The longest of them, in ms. */
    uint32_t silent_max_ms;
    /* Resends at once: a later packet had shown the loss. */
    uint32_t resent_quick;
    /* Resends after waiting for TCP's clock. */
    uint32_t resent_waited;
    /* lwIP was mending a loss at once when last looked at (TF_INFR). */
    bool was_quick;
} conn_t;

/* The connection: one at a time; a second is refused. */
static conn_t conn;
/* Connections taken so far (conn.serial). */
static uint32_t conn_count;

/* TCP'S CLOCK (delivery 64): lwIP counts its waits in steps of this many
   ms (lwipopts.h's TCP_SLOW_INTERVAL), changed by /resend/N until the next
   restart - so two values are compared with the panel never touched. */
#define TCP_STEP_MS 100u
/* The least /resend/N may set, in ms. */
#define TCP_STEP_MIN_MS 20u
/* The most, in ms. */
#define TCP_STEP_MAX_MS 1000u
/* The step now, in ms - always even (lwipopts.h declares it). */
unsigned int tcp_step_ms = TCP_STEP_MS;
/* Nothing acknowledged for this long in a timing counts as silence, in
   ms: some twenty pings. */
#define SILENT_MS 100u

/* lwIP: half a step has passed - TCP's timers run (its tcp_tmr does the
   slow ones at every second call), and the next half is asked for. A
   resend the timing waited for can only begin in here: counted. */
static void tcp_clock(void *arg) {
    (void)arg;
    const struct tcp_pcb *pcb = conn.pcb;
    u8_t before = pcb ? pcb->nrtx : 0;
    tcp_tmr();
    if (conn.pcb && conn.pcb == pcb && pcb->nrtx > before)   /* on_err takes a dead one away */
        conn.resent_waited++;
    sys_timeout(tcp_step_ms / 2u, tcp_clock, NULL);
}

/* Looked at each time round the main loop: lwIP began to mend a loss at
   once (one begun and over within a round is not seen). */
static void watch_quick(void) {
    bool quick = conn.pcb && (conn.pcb->flags & TF_INFR) != 0;
    if (quick && !conn.was_quick)
        conn.resent_quick++;
    conn.was_quick = quick;
}

/* The screen is running (the Presto's started at power-on). */
static bool screen_on;
/* The screen's mode now: kept from one timing to the next. */
static screen_mode_t screen_mode = SCREEN_OFF;
/* The board's address, as text, for the screen. */
static char ip_text[16];
#if SCREEN
/* Lines of the last timing on the screen (two until delivery 17; the
   last two now the read-ahead's waits). */
#define RESULT_LINES 4
/* The last timing, for the screen (empty before the first). */
static char result_lines[RESULT_LINES][SCREEN_LINE_LEN];
#endif

#if SCREEN
/* Empties the result lines before a new result is written into them. */
static void clear_results(void) {
    memset(result_lines, 0, sizeof result_lines);
    screen_set_graph(NULL, NULL, 0, NULL, NULL);   /* a book's graph set again after */
}
#endif

#if SCREEN && CARD
/* THE SPEED GRAPH (delivery 20): a link book's bytes acknowledged each
   second, kept in up to SCREEN_GRAPH_MAX columns of equal time - when a
   long book fills them, pairs are merged and each column covers twice
   the time, so any length fits. */
static uint64_t graph_bytes[SCREEN_GRAPH_MAX];
/* Milliseconds counted into each column. */
static uint32_t graph_ms[SCREEN_GRAPH_MAX];
/* What was seen in each column's time (delivery 25): GRAPH_SEEN_* bits,
   merged with the columns. */
static uint8_t graph_seen[SCREEN_GRAPH_MAX];
/* A resend going (link_book_signs). */
#define GRAPH_SEEN_RESENT 1u
/* The reader's window shut. */
#define GRAPH_SEEN_SHUT 2u
/* lwIP short of memory (its TCP or heap out-of-memory counts rose). */
#define GRAPH_SEEN_NO_MEMORY 4u
/* Columns in use. */
static int graph_n;
/* Milliseconds each column covers (1000 at a book's start). */
static uint32_t graph_width_ms = 1000;
/* The book's bytes acknowledged at the last sample. */
static uint64_t graph_have;
/* Its seconds since the book began at the last sample. */
static double graph_secs;
/* THE BOOK'S PEAK (delivery 38, the owner 2026-12-17 12:12: "So the
   max is not the max speed but the max graph - that sounds dumb... It
   still hit 1.72"): the best stretch between two samples (about a
   second each) of PEAK_MIN_MS or more, in MB/s - kept whole while the
   columns merge (a merged column is the average of the two), shown as
   the graph's "max" and the scale its bars are drawn to. */
static double graph_peak;
/* A stretch shorter than this (the last one, cut by the book's end)
   does not count for the peak, in ms. */
#define PEAK_MIN_MS 500u

/* lwIP's out-of-memory counts together (TCP's and the heap's), and their
   value when the book began. */
static uint32_t no_memory_count(void) {
    return (uint32_t)lwip_stats.tcp.memerr + (uint32_t)lwip_stats.mem.err;
}
/* no_memory_count() at the last sample (UINT32_MAX: none yet). */
static uint32_t graph_no_memory = UINT32_MAX;
/* no_memory_count() when the book began. */
static uint32_t book_no_memory;

/* What was seen since the last sample, as GRAPH_SEEN_* bits; signs
   filled with the book's counts. */
static uint8_t graph_seen_now(link_signs_t *signs) {
    link_book_signs(signs);
    uint32_t nm = no_memory_count();
    uint8_t seen = 0;
    if (signs->resent)
        seen |= GRAPH_SEEN_RESENT;
    if (signs->window_shut)
        seen |= GRAPH_SEEN_SHUT;
    if (graph_no_memory != UINT32_MAX && nm != graph_no_memory)
        seen |= GRAPH_SEEN_NO_MEMORY;
    graph_no_memory = nm;
    return seen;
}

/* The line of what was seen in the book: resends, shut windows, lwIP
   short of memory - "resent 3 shut 0 nomem 41". */
static void seen_line(char *line, size_t len, const link_signs_t *signs) {
    snprintf(line, len, "resent %lu shut %lu nomem %lu", (unsigned long)signs->resends,
             (unsigned long)signs->shuts, (unsigned long)(no_memory_count() - book_no_memory));
}

/* Begins a new graph. */
static void graph_reset(void) {
    memset(graph_bytes, 0, sizeof graph_bytes);
    memset(graph_ms, 0, sizeof graph_ms);
    memset(graph_seen, 0, sizeof graph_seen);
    graph_n = 0;
    graph_width_ms = 1000;
    graph_have = 0;
    graph_secs = 0;
    graph_peak = 0;
    book_no_memory = no_memory_count();
    graph_no_memory = UINT32_MAX;
}

/* Counts what was acknowledged since the last sample into the column
   of the time it began (pairs merged while that is past the last). */
static void graph_add(uint64_t have, double secs, uint8_t seen) {
    /* the first book since power-on (delivery 23: until then the width
       was 0, and the RP2350 divides by 0 quietly - every second fell in
       column 0, max = min), or another book (or block) */
    if (graph_width_ms == 0 || graph_n == 0 || have < graph_have || secs < graph_secs)
        graph_reset();
    uint64_t bytes = have - graph_have;
    uint32_t ms = (uint32_t)((secs - graph_secs) * 1000.0);
    uint32_t start_ms = (uint32_t)(graph_secs * 1000.0);
    if (ms >= PEAK_MIN_MS) {             /* the book's peak (delivery 38) */
        double r = (double)bytes / (double)ms / 1000.0;   /* MB/s */
        if (r > graph_peak)
            graph_peak = r;
    }
    graph_have = have;
    graph_secs = secs;
    int col = (int)(start_ms / graph_width_ms);
    while (col >= SCREEN_GRAPH_MAX) {
        for (int i = 0; i < SCREEN_GRAPH_MAX / 2; i++) {
            graph_bytes[i] = graph_bytes[2 * i] + graph_bytes[2 * i + 1];
            graph_ms[i] = graph_ms[2 * i] + graph_ms[2 * i + 1];
            graph_seen[i] = (uint8_t)(graph_seen[2 * i] | graph_seen[2 * i + 1]);
        }
        memset(graph_bytes + SCREEN_GRAPH_MAX / 2, 0, sizeof graph_bytes / 2);
        memset(graph_ms + SCREEN_GRAPH_MAX / 2, 0, sizeof graph_ms / 2);
        memset(graph_seen + SCREEN_GRAPH_MAX / 2, 0, sizeof graph_seen / 2);
        graph_n = (graph_n + 1) / 2;
        graph_width_ms *= 2;
        col = (int)(start_ms / graph_width_ms);
    }
    graph_bytes[col] += bytes;
    graph_ms[col] += ms;
    graph_seen[col] |= seen;
    if (col + 1 > graph_n)
        graph_n = col + 1;
}

/* Gives the screen the graph: each column's rate against the fastest
   (the graph's top), labelled with it, the slowest (delivery 21, the
   owner 20:46 "Maybe max + min values?") and the time; and, at the
   book's end (to_serial), every column's rate on the serial port. */
static void graph_show(bool to_serial) {
    static uint8_t bars[SCREEN_GRAPH_MAX];   /* static: core 0's stack is 4 KB */
    static uint8_t kinds[SCREEN_GRAPH_MAX];
    static double rates[SCREEN_GRAPH_MAX];
    double top = 0, low = -1;
    for (int i = 0; i < graph_n; i++) {
        rates[i] = graph_ms[i] ? (double)graph_bytes[i] / (double)graph_ms[i] / 1000.0 : 0;   /* MB/s */
        if (rates[i] > top)
            top = rates[i];
        if (graph_ms[i] && (low < 0 || rates[i] < low))   /* columns with time in them */
            low = rates[i];
    }
    if (low < 0)
        low = 0;
    double scale = graph_peak > top ? graph_peak : top;   /* the bars against the peak */
    for (int i = 0; i < graph_n; i++) {
        bars[i] = scale > 0 ? (uint8_t)(rates[i] / scale * 255.0 + 0.5) : 0;
        kinds[i] = (graph_seen[i] & GRAPH_SEEN_NO_MEMORY) ? GRAPH_NO_MEMORY
                   : (graph_seen[i] & GRAPH_SEEN_RESENT) ? GRAPH_RESENT
                   : (graph_seen[i] & GRAPH_SEEN_SHUT)   ? GRAPH_SHUT
                                                         : GRAPH_PLAIN;
    }
    char top_label[SCREEN_LABEL_LEN], right_label[SCREEN_LABEL_LEN];
    snprintf(top_label, sizeof top_label, "max %.2f  min %.2f", scale, low);
    snprintf(right_label, sizeof right_label, "%.0f s", graph_secs);
    screen_set_graph(bars, kinds, graph_n, top_label, right_label);
    if (to_serial) {
        printf("graph, MB/s each %.0f s (max %.2f - the best second; columns %.2f - %.2f; m: short of "
               "memory, r: resent, s: window shut):", graph_width_ms / 1000.0, scale, low, top);
        for (int i = 0; i < graph_n; i++)
            printf(" %.2f%s%s%s", rates[i], (graph_seen[i] & GRAPH_SEEN_NO_MEMORY) ? "m" : "",
                   (graph_seen[i] & GRAPH_SEEN_RESENT) ? "r" : "", (graph_seen[i] & GRAPH_SEEN_SHUT) ? "s" : "");
        printf("\n");
    }
}
#endif

#if CARD
/* The last stream's waits (card.h), printed as a line on the serial
   port and, on the screen, result line 2: how long the WiFi waited for
   the card (the ring empty) and the card for the WiFi (the ring full).
   Printed here, not into a caller's 300 bytes (delivery 51: core 0's
   stack). */
static void stream_waits(void) {
    card_stream_stats_t st;
    card_stream_stats(&st);
    double read_s = (double)st.read_us / 1e6;
    printf("ring: empty %lu times, %.1f s (the WiFi waiting for the card); full %lu times, "
           "%.1f s (the card waiting for the WiFi); card reading %.1f s, %.2f MB/s while reading\n",
           (unsigned long)st.empty_count, (double)st.empty_us / 1e6, (unsigned long)st.full_count,
           (double)st.full_us / 1e6, read_s, read_s > 0 ? (double)st.bytes / read_s / 1e6 : 0);
#if SCREEN
    snprintf(result_lines[2], SCREEN_LINE_LEN, "empty %.1f s  full %.1f s", (double)st.empty_us / 1e6,
             (double)st.full_us / 1e6);
#endif
}
#endif

/* Core 0 is in lwIP: in a poll of it, or in a packet the radio's driver
   handed to it (__wrap_cyw43_cb_process_ethernet). */
static bool in_lwip;
/* A packet is being worked through now. */
static bool in_packet;
/* Packets that came inside another, dropped. */
static uint32_t packets_inside;

/* The driver's own, which hands a packet to lwIP. */
void __real_cyw43_cb_process_ethernet(void *cb_data, int itf, size_t len, const uint8_t *buf);
/* In its place (the linker's --wrap, CMakeLists.txt). */
void __wrap_cyw43_cb_process_ethernet(void *cb_data, int itf, size_t len, const uint8_t *buf);

/* NO PACKET INSIDE ANOTHER (delivery 70). Asked anything (the signal, a
   join), the radio's driver hands lwIP the packets that come while it waits
   for the answer (cyw43_do_ioctl). Asked from one of lwIP's callbacks, that
   is lwIP begun again inside itself, which it is not made for: its notes of
   the first packet are written over, and a connection being reset is reset
   again, deeper each time, until the stack is full (link.c's ended). So
   nothing here asks the radio from inside lwIP (rssi_now), and should
   something yet do so, the packet is dropped, as the driver itself does
   while it waits to send: TCP sends it again. */
void __wrap_cyw43_cb_process_ethernet(void *cb_data, int itf, size_t len, const uint8_t *buf) {
    if (in_packet) {
        packets_inside++;
        return;
    }
    bool was = in_lwip;
    in_lwip = true;
    in_packet = true;
    __real_cyw43_cb_process_ethernet(cb_data, itf, len, buf);
    in_packet = false;
    in_lwip = was;
}

/* The signal's strength now, in dBm; 0 when not known - inside lwIP too,
   where the radio is not to be asked (above). The main loop's, then: the
   signal each second (signal_take), a timing's end (report), a join. */
static int32_t rssi_now(void) {
    int32_t rssi = 0;
    if (in_lwip)
        return 0;
    if (cyw43_wifi_get_rssi(&cyw43_state, &rssi) != 0)
        rssi = 0;
    return rssi;
}

#if SCREEN
/* What the screen says the board is doing (the last show_status or
   post_status) - drawn again each minute for the clock (delivery 30). */
static char last_doing[SCREEN_LINE_LEN] = "waiting";

/* THE SIGNAL KEPT FRESH (delivery 61, the owner 2026-12-18 15:02: "But I
   also had worse figues there - need an updating rssi"): until then it
   was read only at a test's start and end, so a panel moved about said
   the old figure, and one reading may be 5 dB off the next. Read each
   second while nothing is sent or read (signal_take), shown as the mean
   of the newest SIGNAL_MEAN, bars, and the range of the last
   SIGNAL_KEPT - a spot is good when all of the range is. */

/* Readings kept: the range's. */
#define SIGNAL_KEPT 10
/* The newest of them that make the figure shown. */
#define SIGNAL_MEAN 3
/* Readings older than this, in ms, are forgotten at the next (a test or
   a book went between - the panel may have moved). */
#define SIGNAL_OLD_MS 5000u
/* The readings, in dBm, the next at signal_count % SIGNAL_KEPT. */
static int8_t signal_read[SIGNAL_KEPT];
/* Readings taken since the last forgetting. */
static unsigned signal_count;
/* When the newest was taken, in ms. */
static uint32_t signal_ms;
/* The signal's strength as shown: the mean of the newest readings (0
   before the first). A download's progress uses it as it is, not asking
   the radio each second. */
static long last_rssi;
/* The signal's line as last put on the screen; "" when the picture was
   not taken. */
static char signal_shown[SCREEN_LINE_LEN];

/* Reads the signal's strength once into the readings and last_rssi. */
static void signal_take(void) {
    int v = (int)rssi_now();
    uint32_t now = to_ms_since_boot(get_absolute_time());
    if (v >= 0 || v < -120)              /* not known */
        return;
    if (now - signal_ms > SIGNAL_OLD_MS)
        signal_count = 0;
    signal_ms = now;
    signal_read[signal_count++ % SIGNAL_KEPT] = (int8_t)v;
    unsigned n = signal_count < SIGNAL_MEAN ? signal_count : SIGNAL_MEAN;
    long sum = 0;
    for (unsigned i = 1; i <= n; i++)
        sum += signal_read[(signal_count - i) % SIGNAL_KEPT];
    last_rssi = (sum - (long)(n / 2u)) / (long)n;   /* to the nearest (below zero) */
}

/* The signal's line into out: "rssi -57 dBm ####. -61..-55" - the figure,
   bars (5 from -55, 4 from -60, 3 from -65, 2 from -70: the bedroom of
   2026-12-18 gave some 0.9 MB/s at -60 and 0.1 - 0.3 from -65 down), and
   once there are a few readings their range. */
static void signal_line(char *out, size_t cap) {
    int bars = last_rssi == 0 ? 0 : last_rssi >= -55 ? 5 : last_rssi >= -60 ? 4 : last_rssi >= -65 ? 3
             : last_rssi >= -70 ? 2 : 1;
    int len = snprintf(out, cap, "rssi %ld dBm %.*s%.*s", last_rssi, bars, "#####", 5 - bars, ".....");
    unsigned n = signal_count < SIGNAL_KEPT ? signal_count : SIGNAL_KEPT;
    if (n < 4 || len < 0 || (size_t)len >= cap)
        return;
    int8_t low = 0, high = -128;
    for (unsigned i = 0; i < n; i++) {
        if (signal_read[i] < low)
            low = signal_read[i];
        if (signal_read[i] > high)
            high = signal_read[i];
    }
    snprintf(out + len, cap - (size_t)len, " %d..%d", low, high);
}

#if CARD
/* The panel's line (link_panel_line) as last put on the screen; "" when
   the picture was not taken - drawn again when it differs (main). */
static char panel_shown[SCREEN_LINE_LEN];
#endif

/* The screen's lines: the board, its address, the signal (as the main loop
   last read it - until delivery 70 the radio was asked here, deep in the
   stack and inside lwIP too), the mode, the panel and its books (delivery 60: the owner
   12:00, "Card swap should update UI"), what it is doing and the last
   result. Returns
   how many. */
static int build_status(char lines[][SCREEN_LINE_LEN], const char *doing) {
    int n = 0;
    memset(lines, 0, SCREEN_LINES * SCREEN_LINE_LEN);
    char hhmm[24];
    clock_format(time_us_64(), false, hhmm, sizeof hhmm);   /* "22:16:05" - "" before NTP */
    hhmm[5] = '\0';                     /* "22:16" */
    /* the time at the right end of the 29 characters that fit (delivery
       32: "speedtest  PicoPanel 30  23:37" was 30 - its last digit cut,
       the owner 23:37) */
    char left[SCREEN_LINE_LEN];
    snprintf(left, sizeof left, "PicoPanel %d", PICOPANEL_BUILD);   /* "speedtest PicoPanel N" until 104 */
    int room = SCREEN_FIT - (int)strlen(hhmm) - (hhmm[0] ? 1 : 0);
    snprintf(lines[n++], SCREEN_LINE_LEN, "%-*.*s%s%s", room, room, left, hhmm[0] ? " " : "", hhmm);
    snprintf(lines[n++], SCREEN_LINE_LEN, "%.15s:%d", ip_text[0] ? ip_text : "-", PORT);
    signal_line(lines[n], SCREEN_LINE_LEN);
    memcpy(signal_shown, lines[n], sizeof signal_shown);
    n++;
    snprintf(lines[n++], SCREEN_LINE_LEN, "screen %s, %s, %s", mode_names[screen_mode],
             LWIP_IN_PSRAM ? "PSRAM" : "SRAM", LWIP_NETIF_TX_SINGLE_PBUF ? "copy" : "no copy");
#if CARD
    link_panel_line(lines[n], SCREEN_LINE_LEN);
    memcpy(panel_shown, lines[n], sizeof panel_shown);
#endif
    n++;                                 /* (a blank line with no card reader built in) */
    snprintf(lines[n++], SCREEN_LINE_LEN, "%.29s", doing);
    for (int i = 0; i < RESULT_LINES; i++)
        memcpy(lines[n++], result_lines[i], SCREEN_LINE_LEN);
    return n;
}
#endif

/* Shows on the screen (when there is one) the board, its address, the
   signal, the mode, what it is doing and the last timing, and waits
   until core 1 has drawn it. Never inlined (delivery 51): its 320 bytes
   of lines are then on the stack only while it runs, not for the whole
   of a caller - main's above all. */
static void __attribute__((noinline)) show_status(const char *doing) {
#if SCREEN
    char lines[SCREEN_LINES][SCREEN_LINE_LEN];
    if (doing != last_doing)             /* the minute's redraw passes it back */
        snprintf(last_doing, sizeof last_doing, "%s", doing);
    if (!screen_on || touchtest_on())    /* the touch test's screen: shown when it is over */
        return;
#if HOME
    /* something to be seen: the screen lit for it (not while a reader is sent
       something) - and said by the home screen, which has `doing` from
       home_fill, unless "Details" is on (delivery 98) */
    home_wake(false);
    if (!home_details())
        return;
#endif
    int n = build_status(lines, doing);
    if (!screen_show(screen_mode, (const char (*)[SCREEN_LINE_LEN])lines, n))
        printf("screen: core 1 did not answer\n");
#else
    (void)doing;
#endif
}

#if SCREEN
/* The same, without waiting (a download's
   progress; the clock each minute): dropped when core 1 has not drawn
   the one before. Never inlined, as show_status. */
static void __attribute__((noinline)) post_status(const char *doing) {
    char lines[SCREEN_LINES][SCREEN_LINE_LEN];
    if (doing != last_doing)             /* the minute's redraw passes it back */
        snprintf(last_doing, sizeof last_doing, "%s", doing);
    if (!screen_on || touchtest_on())    /* the touch test's screen: shown when it is over */
        return;
#if HOME
    if (!home_details())                 /* dark, or the home screen's: it lights nothing (delivery 98) */
        return;
#endif
    int n = build_status(lines, doing);
    if (!screen_post(screen_mode, (const char (*)[SCREEN_LINE_LEN])lines, n)) {
        signal_shown[0] = '\0';          /* dropped: tried again */
#if CARD
        panel_shown[0] = '\0';           /* dropped: the panel's line is tried again */
#endif
    }
}
#endif

/* Reads the request's line: "GET /N", "GET /N/word", "GET /word" or
   "GET /". mb gets the MB asked for (DEFAULT_MB when no number; clamped
   to 1 - MAX_MB); a word is a screen mode (mode gets it; -1 when none)
   or "card" / "read" (source gets it; SRC_MEMORY when none). Returns
   false when a word is there that names neither. */
static bool parse_request(const char *req, uint32_t *mb, int *mode, source_t *source) {
    *mb = DEFAULT_MB;
    *mode = -1;
    *source = SRC_MEMORY;
    if (strncmp(req, "GET /", 5) != 0)
        return true;                     /* as before: the default */
    const char *p = req + 5;
    if (*p >= '0' && *p <= '9') {
        uint32_t v = 0;
        for (; *p >= '0' && *p <= '9'; p++)
            if (v < 100000u)             /* no overflow; clamped below */
                v = v * 10u + (uint32_t)(*p - '0');
        if (v < 1u)
            v = 1u;
        if (v > MAX_MB)
            v = MAX_MB;
        *mb = v;
        if (*p == '/')
            p++;
    }
    size_t len = 0;
    while (p[len] && p[len] != ' ' && p[len] != '?' && p[len] != '/' &&
           p[len] != '\r' && p[len] != '\n')
        len++;
    if (len == 0)
        return true;
    for (int m = 0; m < SCREEN_MODES; m++) {
        if (strlen(mode_names[m]) == len && strncmp(p, mode_names[m], len) == 0) {
            *mode = m;
            return true;
        }
    }
    if (len == 4 && strncmp(p, "card", 4) == 0) {
        *source = SRC_CARD;
        return true;
    }
    if (len == 4 && strncmp(p, "read", 4) == 0) {
        *source = SRC_READ;
        return true;
    }
    if (len == 6 && strncmp(p, "stream", 6) == 0) {
        *source = SRC_STREAM;
        return true;
    }
    return false;
}

/* True when the screen has the mode (OFF always: with no screen there
   is nothing to turn off). */
static bool has_mode(int mode) {
    if (mode == SCREEN_OFF)
        return true;
#if SCREEN
    return screen_on && screen_has_mode((screen_mode_t)mode);
#else
    return false;
#endif
}

/* The modes this board takes, as addresses with the number given:
   "/64/off /64/still ...". */
static const char *modes_text(const char *number) {
    static char text[96];
    size_t len = 0;
    text[0] = '\0';
    for (int m = 0; m < SCREEN_MODES && len < sizeof text; m++)
        if (has_mode(m))
            len += (size_t)snprintf(text + len, sizeof text - len, "%s/%s/%s",
                                    len ? " " : "", number, mode_names[m]);
    return text;
}

/* Says so when the connection ends with new firmware only partly here (below). */
static void update_broken(void);
/* Ends the connection: lwIP's callbacks taken off, closed (or aborted
   when closing fails, or when abort_it - a connection given up, whose
   other end may never answer a close: delivery 35). Returns ERR_ABRT
   when it aborted - a callback of lwIP's must then return that. */
static err_t finish_conn(bool abort_it) {
    err_t result = ERR_OK;
    /* the card's bytes not all acknowledged: lwIP may still hold them,
       pointing into buffers the next stream reads into - aborted, not
       closed, so nothing more is sent from them (delivery 19) */
    bool card_unsent = conn.stream_mine && conn.started && !conn.refused &&
                       conn.acked < (uint64_t)conn.header_len + conn.total;
#if CARD
    /* only the stream this connection started (delivery 51): a /N/card
       refused while a link book was going stopped the book's stream */
    if (conn.stream_mine)
        card_stream_stop();
    conn.stream_mine = false;
#endif
    update_broken();
    struct tcp_pcb *pcb = conn.pcb;
    conn.pcb = NULL;
    if (pcb) {
        tcp_arg(pcb, NULL);
        tcp_recv(pcb, NULL);
        tcp_sent(pcb, NULL);
        tcp_err(pcb, NULL);
        if (abort_it || card_unsent || tcp_close(pcb) != ERR_OK) {
            tcp_abort(pcb);
            result = ERR_ABRT;
        }
    }
    return result;
}

/* Ends the connection as finish_conn, closed unless it must be aborted. */
static err_t end_conn(void) {
    return finish_conn(false);
}

#if CARD
/* SRC_CARD: gives lwIP as much of the card's file as its send buffer
   takes, from the buffers core 1 has read ahead (card.h's stream); when
   none is ready it returns, and the main loop calls again. Returns
   ERR_ABRT when the connection was aborted. */
static err_t pump_card(void) {
    while (conn.queued < conn.total) {
        /* room first: a buffer asked for only when lwIP can take it, so
           "empty" counts only the WiFi truly waiting for the card */
        if (tcp_sndbuf(conn.pcb) == 0 || tcp_sndqueuelen(conn.pcb) >= TCP_SND_QUEUELEN - 1)
            break;
        if (conn.avail == 0) {
            int n = card_stream_get(&conn.data);
            if (n == 0)
                break;                   /* core 1 still reading */
            if (n < 0) {
                printf("the card's file ended early: %llu bytes sent\n",
                       (unsigned long long)conn.queued);
                return end_conn();
            }
            conn.avail = n;
        }
        u16_t room = tcp_sndbuf(conn.pcb);
        if (room == 0 || tcp_sndqueuelen(conn.pcb) >= TCP_SND_QUEUELEN - 1)
            break;
        uint32_t n = (uint32_t)conn.avail;
        if (n > room)
            n = room;
        if ((uint64_t)n > conn.total - conn.queued)
            n = (uint32_t)(conn.total - conn.queued);
        /* no copy (delivery 19): lwIP sends from the card's buffer, given
           back to core 1 once acknowledged (on_sent) */
        err_t e = tcp_write(conn.pcb, conn.data, (u16_t)n, 0);
        if (e == ERR_MEM)
            break;                       /* full for now: tcp_sent calls again */
        if (e != ERR_OK) {
            printf("tcp_write failed: %d\n", e);
            return end_conn();
        }
        conn.data += n;
        conn.avail -= (int)n;
        conn.queued += n;
    }
    tcp_output(conn.pcb);
    return ERR_OK;
}
#endif

/* Answers with a short text, then closes (below). */
static err_t answer_text(const char *status, const char *body);
/* Refuses a request with a short text (below). */
static err_t refuse(const char *why);
/* Gives lwIP the next part of a /log (below). */
static err_t pump_log(void);

#if SCREEN
/* Gives lwIP the next part of a /grab (below). */
static err_t pump_grab(void);
/* A code to be typed is on the screen (below). */
static bool code_on_screen(void);

/* /GRAB (delivery 22): the screen's picture as a 24-bit BMP, its rows
   top first (a negative height), each made as it is sent. */

/* Bytes of a grab given to lwIP and not yet acknowledged at most
   (delivery 25: a whole send buffer of its copies left a book short of
   lwIP's heap - its holes in the graph at each grab, 21:16). 8 packets
   since delivery 27 (the owner 21:32, "slow grab?"): 25's 3 were few
   and odd - Windows acknowledges every second packet, so the third
   waited for its delayed acknowledgement each round. 8 (an even number,
   12 KB) beside a book's 23 KB still leaves lwIP's 48 KB heap room. */
#define GRAB_IN_FLIGHT (8 * TCP_MSS)
/* Bytes of the BMP's headers (file 14, picture 40). */
#define BMP_HEAD 54
/* The picture's size while a grab is sent. */
static int grab_w, grab_h;
/* The row made last (-1: none yet), and its bytes. */
static int grab_row = -1;
/* A row as red, green, blue (BMP wants blue, green, red - swapped when
   made). Static: core 0's stack is 4 KB. */
static uint8_t grab_buf[480 * 3];
/* The BMP's headers. */
static uint8_t grab_head[BMP_HEAD];

/* Puts v into p as 4 bytes, the lowest first. */
static void put32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

/* Starts /grab: the headers made, the answer's header sent; the main
   loop's pump sends the rest. */
static err_t __attribute__((noinline)) start_grab(void) {
    if (code_on_screen())
        return refuse("a code is on the panel's screen - no picture of it until it is gone");
#if HOME
    if (home_dark()) {                   /* nothing is drawn while it is dark (delivery 98) */
        home_wake(true);
        return refuse("the screen was dark - it is lit now, as by a touch: ask again");
    }
#endif
    screen_grab_size(&grab_w, &grab_h);
    if (grab_w * 3 > (int)sizeof grab_buf)
        return refuse("the screen is wider than /grab takes");
    uint32_t row_bytes = (uint32_t)grab_w * 3u;          /* 240 and 480 wide: a multiple of 4 */
    uint32_t size = BMP_HEAD + row_bytes * (uint32_t)grab_h;
    memset(grab_head, 0, sizeof grab_head);
    grab_head[0] = 'B';
    grab_head[1] = 'M';
    put32(grab_head + 2, size);
    put32(grab_head + 10, BMP_HEAD);                      /* where the rows begin */
    put32(grab_head + 14, 40);                            /* BITMAPINFOHEADER */
    put32(grab_head + 18, (uint32_t)grab_w);
    put32(grab_head + 22, (uint32_t)(-grab_h));           /* negative: top row first */
    grab_head[26] = 1;                                    /* planes */
    grab_head[28] = 24;                                   /* bits a pixel */
    put32(grab_head + 38, 2835);                          /* 72 dpi */
    put32(grab_head + 42, 2835);
    grab_row = -1;
    conn.source = SRC_GRAB;
    conn.total = size;
    conn.queued = 0;
    conn.acked = 0;
    char header[200];                    /* 130 bytes at most */
    int len = snprintf(header, sizeof header,
                       "HTTP/1.0 200 OK\r\nContent-Type: image/bmp\r\n"
                       "Content-Disposition: inline; filename=\"picopanel-screen.bmp\"\r\n"
                       "Content-Length: %lu\r\n\r\n", (unsigned long)size);
    if (len < 0 || len >= (int)sizeof header)
        return refuse("the answer's header did not fit");
    conn.header_len = (uint32_t)len;
    conn.started = true;
    conn.t0 = get_absolute_time();
    printf("grab: %d x %d, %lu bytes\n", grab_w, grab_h, (unsigned long)size);
    if (tcp_write(conn.pcb, header, (u16_t)len, TCP_WRITE_FLAG_COPY) != ERR_OK)
        return end_conn();
    return pump_grab();
}

/* Gives lwIP as much of the BMP as its send buffer takes: the headers,
   then row after row, each made from the screen when it is reached. */
static err_t pump_grab(void) {
    uint32_t row_bytes = (uint32_t)grab_w * 3u;
    while (conn.queued < conn.total) {
        /* gentle (delivery 25): at most GRAB_IN_FLIGHT unacknowledged, so
           a grab does not take lwIP's heap from a book being sent */
        if ((uint64_t)conn.header_len + conn.queued - conn.acked >= GRAB_IN_FLIGHT)
            break;
        u16_t room = tcp_sndbuf(conn.pcb);
        if (room == 0 || tcp_sndqueuelen(conn.pcb) >= TCP_SND_QUEUELEN - 1)
            break;
        const uint8_t *src;
        uint32_t n;
        if (conn.queued < BMP_HEAD) {
            src = grab_head + conn.queued;
            n = BMP_HEAD - (uint32_t)conn.queued;
        } else {
            uint32_t off = (uint32_t)conn.queued - BMP_HEAD;
            int row = (int)(off / row_bytes);
            if (row != grab_row) {
                if (code_on_screen()) {  /* it came up meanwhile */
                    printf("grab: stopped - a code is on the panel's screen\n");
                    return finish_conn(true);
                }
                screen_grab_row(row, grab_buf);
                for (int x = 0; x < grab_w; x++) {   /* red, green, blue -> blue, green, red */
                    uint8_t t = grab_buf[3 * x];
                    grab_buf[3 * x] = grab_buf[3 * x + 2];
                    grab_buf[3 * x + 2] = t;
                }
                grab_row = row;
            }
            uint32_t in_row = off % row_bytes;
            src = grab_buf + in_row;
            n = row_bytes - in_row;
        }
        if (n > room)
            n = room;
        if (tcp_write(conn.pcb, src, (u16_t)n, TCP_WRITE_FLAG_COPY) != ERR_OK)
            break;                       /* full for now: tcp_sent calls again */
        conn.queued += n;
    }
    tcp_output(conn.pcb);
    return ERR_OK;
}
#endif

/* THE LOG (delivery 28, the owner 21:40: "I have to walk into another
   room every time to stick it by the router"): every line printed -
   the serial port's - kept also in a ring in SRAM, its last LOG_BYTES
   given by /log, with no cable. */

/* Bytes the ring keeps. */
#define LOG_BYTES 8192
#ifndef GRAB_IN_FLIGHT
/* /log's bytes unacknowledged at most (as /grab's, on a build with no
   screen, where /grab's is not defined). */
#define GRAB_IN_FLIGHT (8 * TCP_MSS)
#endif
/* The ring - in SRAM that the start-up code leaves alone, so a restart
   by /reset (the watchdog) keeps it (delivery 29); a power cut does
   not. */
static char __uninitialized_ram(log_ring)[LOG_BYTES];
/* Bytes ever written into it (the next goes at log_written % LOG_BYTES);
   kept with it. */
static volatile uint32_t __uninitialized_ram(log_written);
/* LOG_MAGIC when the ring above is a log of ours (after a power cut the
   SRAM holds noise). */
static uint32_t __uninitialized_ram(log_magic);
/* The ring's mark (ASCII "PPlg"). */
#define LOG_MAGIC 0x676c5050u
/* The ring was kept from before a restart (log_start). */
static bool log_kept;

/* Before anything is printed: the ring kept when the watchdog restarted
   the board and it holds our log, else emptied. */
static void log_start(void) {
    log_kept = watchdog_caused_reboot() && log_magic == LOG_MAGIC;
    if (!log_kept) {
        log_written = 0;
        log_magic = LOG_MAGIC;
    }
}

/* The stdio driver's output: the characters into the ring (both cores
   print through stdio, which takes its own lock around this). */
/* The next character begins a line (its time put first - delivery 30). */
static bool log_line_start = true;

static void log_out_chars(const char *buf, int len) {
    uint32_t w = log_written;
    for (int i = 0; i < len; i++) {
        if (log_line_start) {            /* the time, or the seconds since power-on */
            char stamp[24];
            uint64_t now = time_us_64();
            clock_format(now, false, stamp, sizeof stamp);
            if (!stamp[0])
                snprintf(stamp, sizeof stamp, "+%lu.%lu", (unsigned long)(now / 1000000u),
                         (unsigned long)(now / 100000u % 10u));
            for (const char *p = stamp; *p; p++)
                log_ring[w++ % LOG_BYTES] = *p;
            log_ring[w++ % LOG_BYTES] = ' ';
            log_line_start = false;
        }
        log_ring[w++ % LOG_BYTES] = buf[i];
        if (buf[i] == '\n')
            log_line_start = true;
    }
    log_written = w;
}

/* The ring as a stdio driver beside USB's: printf writes to both. */
static stdio_driver_t log_driver = {
    .out_chars = log_out_chars,
#if PICO_STDIO_ENABLE_CRLF_SUPPORT
    .crlf_enabled = false,
#endif
};

/* /log's part of the ring: from (an index of log_written) for len bytes. */
static uint32_t log_from, log_len;

/* /RESET (delivery 29, the owner 22:05: "a /reset endpoint would be
   useful as well to reboot the thing when needed rather than having to
   go pull plug + put back in"): answered, then the watchdog restarts the
   board from the main loop - between card writes, never in one. Anyone
   on the network may ask it (the test port has no pairing - a spike). */

#if SCREEN
/* The touch test asked for by /touch, begun by the main loop: the chip is
   looked for then, which may take a third of a second. */
static enum {
    /* None. */
    TOUCH_NO = 0,
    /* The test. */
    TOUCH_TEST,
    /* The calibration first. */
    TOUCH_AIM
} touch_due;
#endif

/* A restart is asked for. */
static bool reset_due;
/* When it happens (time for the answer to go). */
static absolute_time_t reset_at;
/* The restart asked for is /setup's, not /reset's (delivery 68). */
static bool reset_to_setup;
/* This start was asked for by /setup, or the board is as after a factory
   reset (store_emptied - a power cut meanwhile does not matter): the WiFi's
   setup comes first. */
static bool setup_wanted;

/* THE WATCHDOG AND THE CRASH NOTE (delivery 35, the owner 2026-12-17
   11:13: the Presto went dark - "black screen" - and off the network
   when the reader was reloaded mid-book; only a power cut brought it
   back, and the power cut took the log). The vendored card library's
   crash.c takes the HardFault vector for its own handler, which ends in
   a breakpoint: with no debugger that locks the core up for good - a
   crash was a dead board, said nowhere. Now:
   - a crash (a HardFault - a panic or a failed assert too, their
     breakpoint ends there) notes where it was in the watchdog's scratch
     registers 0 - 3 (the boot ROM uses 4 - 7; a power cut clears them)
     and restarts the board at once (crash_entry, put into the vector
     table in SRAM over the library's at the start);
   - the chip's watchdog restarts the board when the main loop stops for
     WATCH_MS, or when core 1 has not gone round its loop for
     CORE1_QUIET_MS (core 0 then stops feeding it).
   Both are watchdog restarts, so the log is kept (log_start), and the
   next start says why in it. Where each core was is kept in SRAM the
   start-up code leaves alone (core0_at here, screen_core1_at). */

/* The main loop may stop this long before the watchdog restarts the
   board, in ms (the RP2350's watchdog takes up to 16.7 s). */
#define WATCH_MS 8000u
/* Core 1 may not go round its loop this long before core 0 stops
   feeding the watchdog, in ms. */
#define CORE1_QUIET_MS 3000u
/* Core 1 woken this often when it has not gone round (an idle core 1
   sleeps until woken), in ms. */
#define CORE1_NUDGE_MS 100u
/* scratch[0]: the restart asked by /reset. */
#define WHY_RESET 0x52534554u
/* scratch 0 after /setup: the next start begins with the WiFi's setup
   (delivery 68). */
#define WHY_SETUP 0x57494649u
/* scratch[0] after a factory reset (delivery 77). */
#define WHY_FACTORY 0x4E455731u
/* scratch[0] while a new firmware is on trial (delivery 85), its build in
   scratch[1]: should it stop, the old one says so. */
#define WHY_TRIAL 0x54524C31u
/* scratch[0]: the trial found no network in TRIAL_JOIN_MS. */
#define WHY_NO_NET 0x54524C32u
/* scratch[0]: core 1 quiet - core 0 stopped feeding the watchdog. */
#define WHY_CORE1 0x43524531u
/* scratch[0]: a crash, its core in the low byte; scratch[1] the pc,
   [2] the lr, [3] the CFSR (the fault's cause bits). */
#define WHY_CRASH 0x46415500u
/* The Cortex-M33's Configurable Fault Status Register. */
#define CFSR_ADDR 0xE000ED28u
/* Its bit 20 (UFSR.STKOF): a stack went below its limit (MSPLIM) - core
   0's own (stack_guard, delivery 51) or SQLite's (sqlport.c). */
#define CFSR_STKOF (1u << 20)
/* The SRAM's range, for a crash's stacked frame (main SRAM, 520 KB). */
#define SRAM_FROM 0x20000000u
/* The end of the SRAM's range. */
#define SRAM_TO 0x20082000u

/* Where core 0's main loop is (CORE0_AT_*); kept over a watchdog
   restart. */
static volatile uint32_t __uninitialized_ram(core0_at);
/* Core 0 starting (before the main loop). */
#define CORE0_AT_START 0u
/* In cyw43_arch_poll: lwIP and the WiFi driver - the link's and this
   port's answers run in here. */
#define CORE0_AT_LWIP 1u
/* The screen's clock. */
#define CORE0_AT_CLOCK 2u
/* The WiFi link checked, or joined again. */
#define CORE0_AT_WIFI 3u
/* A card read (/N/read, /N/stream). */
#define CORE0_AT_READ 4u
/* The link's own round (link_poll). */
#define CORE0_AT_LINK 5u
/* /N/card's pump. */
#define CORE0_AT_PUMP 6u
/* This port's connection given up (delivery 35). */
#define CORE0_AT_GIVE_UP 7u
/* The card's slot looked at, or the card formatted (delivery 39). */
#define CORE0_AT_CARD 8u

/* Names of the CORE0_AT_ values, for the restart's line. */
static const char *const core0_at_names[] = {
    "starting", "lwIP (the answers)", "the clock", "the WiFi check", "a card read",
    "the link's round", "/N/card's pump", "giving up a connection", "the card's slot"};
/* Names of the CORE1_AT_ values (screen.h). */
static const char *const core1_at_names[] = {"starting", "an ask (mode, text)", "reading the card",
                                             "drawing", "waiting"};

/* The name of a kept place: noise (a first start) shown as "?". */
static const char *at_name(const char *const *names, size_t n, uint32_t at) {
    return at < n ? names[at] : "?";
}

/* A crash, from crash_isr: where it was into the watchdog's scratch,
   then the board restarted. frame: the stacked registers (r0 - r3, r12,
   lr, pc, xpsr), NULL when the stack pointer was not in SRAM. */
void __attribute__((used, noreturn)) crash_note(const uint32_t *frame) {
    watchdog_hw->scratch[0] = WHY_CRASH | (get_core_num() & 0xFFu);
    watchdog_hw->scratch[1] = frame ? frame[6] : 0u;
    watchdog_hw->scratch[2] = frame ? frame[5] : 0u;
    watchdog_hw->scratch[3] = *(volatile uint32_t *)CFSR_ADDR;
    watchdog_reboot(0, 0, 0);
    for (;;)
        tight_loop_contents();
}

/* The HardFault's entry: the stack the fault used (MSP or PSP, bit 2 of
   the exception return value) checked against the SRAM's range and
   given to crash_note. THE STACK LIMIT IS TAKEN OFF FIRST (delivery 51):
   after a stack overflow (CFSR bit 20) the stack pointer is at or near
   MSPLIM, and this handler's own pushes below it would be a second
   fault inside the HardFault - a locked-up core, the crash never noted
   (the watchdog's restart then said only that the main loop stopped). */
static void __attribute__((naked)) crash_isr(void) {
    __asm volatile(
        "movs r0, #0\n"
        "msr msplim, r0\n"
        "tst lr, #4\n"
        "ite eq\n"
        "mrseq r0, msp\n"
        "mrsne r0, psp\n"
        "ldr r1, =0x20000000\n"
        "cmp r0, r1\n"
        "blo 1f\n"
        "ldr r1, =0x20081fe0\n"
        "cmp r0, r1\n"
        "bls 2f\n"
        "1:\n"
        "movs r0, #0\n"
        "2:\n"
        "b crash_note\n"
        ".ltorg\n");
}

/* The linker's: the bottom of core 0's stack (its top less
   PICO_STACK_SIZE - 4 KB since delivery 51, CMakeLists.txt). */
extern char __StackBottom;

/* CORE 0'S STACK GUARDED (delivery 51): the SDK's start-up leaves the
   Cortex-M33's stack limit (MSPLIM) at 0 - no limit - so a stack grown
   past its room wrote over what lies below it and nothing said so (the
   code review: with 2 KB reserved, a book's end was reckoned at some 3.1
   KB - it worked only because the 4 KB below happened to be empty). The
   limit is set at the stack's bottom: an overflow is now a fault, and
   the next start's first line says so (CFSR bit 20). sqlport.c's switch
   to SQLite's stack keeps and puts back this limit. Core 1's stack has
   no limit set. */
static void stack_guard(void) {
    __asm volatile("msr msplim, %0" : : "r"(&__StackBottom));
}

#if CARD
/* The panel's own files on the card are still to be looked at for a
   missing date (card_date_files, delivery 57): from the start and from
   each card put in, until the look has been made with the time known. */
static bool dates_due = true;
#endif

/* Puts crash_isr into the HardFault's place in the vector table (both
   cores use the one in SRAM); false when the table is not in SRAM. */
static bool crash_start(void) {
    uint32_t vtor = scb_hw->vtor;
    if (vtor < SRAM_FROM || vtor >= SRAM_TO)
        return false;
    ((volatile uint32_t *)vtor)[3] = (uint32_t)crash_isr;   /* 3: HardFault */
    __dsb();
    __isb();
    return true;
}

/* The last restart, said in words into why (cap bytes); scratch 0 - 3
   emptied after. Only after a watchdog restart (log_kept). */
static void restart_why(char *why, size_t cap) {
    uint32_t s0 = watchdog_hw->scratch[0], s1 = watchdog_hw->scratch[1];
    uint32_t s2 = watchdog_hw->scratch[2], s3 = watchdog_hw->scratch[3];
#if SCREEN
    uint32_t c0 = core0_at, c1 = screen_core1_at();
#else
    uint32_t c0 = core0_at, c1 = 0;      /* no core 1 */
#endif
    if (s0 == WHY_RESET)
        snprintf(why, cap, "restarted by /reset");
    else if (s0 == WHY_SETUP)
        snprintf(why, cap, "restarted by /setup");
    else if (s0 == WHY_FACTORY)
        snprintf(why, cap, "restarted after a FACTORY RESET");
    else if ((s0 & 0xFFFFFF00u) == WHY_CRASH)
        snprintf(why, cap,
                 "restarted after A CRASH on core %lu: pc 0x%08lx, lr 0x%08lx, cfsr 0x%08lx%s "
                 "(core 0 at %s, core 1 at %s)",
                 (unsigned long)(s0 & 0xFFu), (unsigned long)s1, (unsigned long)s2, (unsigned long)s3,
                 (s3 & CFSR_STKOF) ? " - A STACK OVERFLOWED (pc and lr may be noise)" : "",
                 at_name(core0_at_names, count_of(core0_at_names), c0),
                 at_name(core1_at_names, count_of(core1_at_names), c1));
    else if (s0 == WHY_TRIAL)
        snprintf(why, cap, "THE NEW FIRMWARE, build %lu, STOPPED OR WAS RESTARTED on its trial", (unsigned long)s1);
    else if (s0 == WHY_NO_NET)
        snprintf(why, cap, "THE NEW FIRMWARE, build %lu, joined no network on its trial", (unsigned long)s1);
    else if (s0 == WHY_CORE1)
        snprintf(why, cap, "restarted by the watchdog: CORE 1 STOPPED at %s (core 0 at %s)",
                 at_name(core1_at_names, count_of(core1_at_names), c1),
                 at_name(core0_at_names, count_of(core0_at_names), c0));
    else
        snprintf(why, cap, "restarted by the watchdog: THE MAIN LOOP STOPPED at %s (core 1 at %s)",
                 at_name(core0_at_names, count_of(core0_at_names), c0),
                 at_name(core1_at_names, count_of(core1_at_names), c1));
    setup_wanted = s0 == WHY_SETUP;
    for (int i = 0; i < 4; i++)
        watchdog_hw->scratch[i] = 0;
}

/* Core 1's beats when last seen to change, and when (watch_feed). */
static uint32_t core1_beats_seen, core1_beats_ms;
/* When core 1 was last woken by watch_feed, in ms. */
static uint32_t core1_nudged_ms;
/* The watchdog is running (watch_start). */
static bool watching;

/* Starts the watchdog (after the screen and the card are up). */
static void watch_start(void) {
#if SCREEN
    core1_beats_seen = screen_core1_beats();
#endif
    core1_beats_ms = to_ms_since_boot(get_absolute_time());
    watchdog_enable(WATCH_MS, true);     /* paused while a debugger halts the cores */
    watching = true;
}

/* Feeds the watchdog - unless core 1 runs (the screen started) and has
   not gone round its loop for CORE1_QUIET_MS: then the watchdog
   restarts the board. Called by every loop of core 0's that may run
   long. */
static void watch_feed(void) {
    if (!watching)
        return;
    uint32_t now = to_ms_since_boot(get_absolute_time());
#if SCREEN
    if (screen_on) {
        uint32_t beats = screen_core1_beats();
        if (beats != core1_beats_seen) {
            core1_beats_seen = beats;
            core1_beats_ms = now;
        } else if (now - core1_nudged_ms >= CORE1_NUDGE_MS) {
            core1_nudged_ms = now;
            __sev();                     /* an idle core 1 woken, so it goes round */
        }
        if (now - core1_beats_ms >= CORE1_QUIET_MS) {
            watchdog_hw->scratch[0] = WHY_CORE1;
            return;                      /* not fed */
        }
    }
#endif
    watchdog_update();
}

/* How long the PC is given to see the panel leave its USB, in ms. */
#define USB_LEAVE_MS 600u

/* LEAVES THE USB BEFORE A RESTART OR AN UPDATE'S WRITING (delivery 87, the owner
   2026-12-19 23:25: Windows no longer knew the panels after some updates, till
   ejected or restarted): as a plug pulled, not gone silent in the middle. What is
   printed after goes to /log alone. A PC that is not there is not waited for. */
static void usb_leave(void) {
    if (!tud_connected())
        return;
    stdio_flush();
    stdio_set_driver_enabled(&stdio_usb, false);
    tud_disconnect();
    absolute_time_t until = make_timeout_time_ms(USB_LEAVE_MS);
    while (!time_reached(until)) {
        watch_feed();
        sleep_ms(10);
    }
}

#if SCREEN && CARD
/* Back on it: the update was not done. */
static void usb_back(void) {
    tud_connect();
    stdio_set_driver_enabled(&stdio_usb, true);
}
#endif

/* A start that cannot go on once the watchdog runs: left to it - the
   board restarts in WATCH_MS and tries again, the log kept (returning
   from main would end in a breakpoint, taken for a crash). */
static void __attribute__((noreturn)) start_failed(void) {
    for (;;)
        tight_loop_contents();
}

/* Answers /reset and asks the main loop to restart in 0.3 s. */
static err_t answer_reset(void) {
    printf("restarting in 0.3 s (/reset)\n");
    reset_due = true;
    reset_at = make_timeout_time_ms(300);
    return answer_text("200 OK", "restarting in 0.3 s - the log is kept (/log)");
}

#if SCREEN
/* Answers /setup and asks for a restart into the WiFi's setup (delivery 68):
   the hotspot and its QR code on the panel's screen, whatever networks are
   known. With no phone on it for ten minutes the known ones are joined
   again. Not while a book is sent or the card filled. */
static err_t answer_setup(void) {
#if CARD
    if (card_stream_busy())
        return refuse("a book is being sent, or the card filled - try again after");
#endif
    if (!screen_on)
        return refuse("the screen did not start - the setup's code could not be shown");
    printf("restarting into the WiFi's setup in 0.3 s (/setup)\n");
    reset_due = true;
    reset_to_setup = true;
    reset_at = make_timeout_time_ms(300);
    return answer_text("200 OK", "restarting into the WiFi's setup - the code to scan is on the panel's screen; "
                                 "/log has what came of it, once the panel is back on a network");
}
#endif

#if SCREEN
/* A brightness set is written to flash once it has stood this long, in ms, and
   nothing is sent: the screen goes dark for it, and a slider's every step is not
   to wear the flash. SINCE DELIVERY 98 WHEN THE SCREEN IS NEXT DARK ANYWAY
   (home.h: two minutes untouched) and no reader is sent anything - it does not
   blink at who has just set it; before a /reset as ever. Since 99 not while it
   is dark for a reader, nor in the seconds after one. */
#define BRIGHT_SAVE_MS 3000u
/* ... AND AT THE LATEST THIS LONG AFTER IT WAS SET, the screen lit or not
   (delivery 112): "Screen Blank" can keep it lit for half an hour, or for
   good, and what was set is not to be lost to a plug pulled meanwhile. The
   screen blinks once then, a minute after the last touch of a minus or plus. */
#define SETTING_LATE_MS 60000u
/* A brightness set - or, since 112, the screen's time ("Screen Blank") - is
   not written yet. */
static bool bright_due;
/* When it may be. */
static absolute_time_t bright_at;
/* When it is, whatever the screen shows. */
static absolute_time_t bright_late_at;

/* /brightness says how bright the screen is; /brightness/N sets it, 1 to 100
   (delivery 87). */
static err_t __attribute__((noinline)) answer_brightness(void) {
    const char *r = conn.req + 15;       /* after "GET /brightness" */
    char text[120];
    if (*r == '/') {
        char *end;
        unsigned long n = strtoul(r + 1, &end, 10);
        if (end == r + 1 || !strchr(" ?\r\n", *end) || n < 1 || n > 100)
            return refuse("/brightness/N: N from 1 to 100");
        if ((int)n != store_bright()) {
            store_set_bright((int)n);
            bright_due = true;
            bright_at = make_timeout_time_ms(BRIGHT_SAVE_MS);
            bright_late_at = make_timeout_time_ms(SETTING_LATE_MS);
            printf("brightness: %lu\n", n);
        }
        screen_set_brightness((int)n);
    }
    snprintf(text, sizeof text, "brightness %d of 100%s - /brightness/N sets it", store_bright(),
             bright_due ? ", kept when the screen is next dark" : "");
    return answer_text("200 OK", text);
}

#if CARD
/* Writes the panel's id, nick and pairings, from the main loop, the screen dark
   for that tenth of a second (delivery 117; ident.h). */
static void __attribute__((noinline)) ident_write(void) {
    screen_mode_t was = screen_mode;
    screen_show(SCREEN_OFF, NULL, 0);
    link_save();
    screen_mode = was;
#if HOME
    home_redraw();
#else
    show_status(last_doing);
#endif
}
#endif

/* Writes it, from the main loop, the screen dark meanwhile (store.h). */
static void __attribute__((noinline)) bright_save(void) {
    bright_due = false;
    screen_mode_t was = screen_mode;
    screen_show(SCREEN_OFF, NULL, 0);
    printf(store_save(false) ? "settings: brightness %d, screen blank %d min - kept\n"
                             : "settings: brightness %d, screen blank %d min - NOT KEPT, good until a restart\n",
           store_bright(), store_blank());
    screen_mode = was;
#if HOME
    home_redraw();                       /* dark as it was, or (before a /reset) its picture again */
#else
    show_status(last_doing);
#endif
}

#if HOME
/* The home screen's two buttons: the brightness a step up or down - 1, 5, 10,
   then by tens to 100; as the eye takes it (screen_set_brightness). */
static void __attribute__((noinline)) bright_step(bool up) {
    static const uint8_t steps[] = {1, 5, 10, 20, 30, 40, 50, 60, 70, 80, 90, 100};
    int was = store_bright(), to = was;
    for (size_t i = 0; i < sizeof steps; i++) {
        if (up && steps[i] > was) {
            to = steps[i];
            break;
        }
        if (!up && steps[i] < was)
            to = steps[i];
    }
    if (to == was)
        return;
    store_set_bright(to);
    screen_set_brightness(to);
    bright_due = true;
    bright_at = make_timeout_time_ms(BRIGHT_SAVE_MS);
    bright_late_at = make_timeout_time_ms(SETTING_LATE_MS);
    printf("brightness: %d (touched)\n", to);
}

/* "SCREEN BLANK" (delivery 112; the owner 2026-12-21 10:20: "Add a Screen Blank
   menu item like the brightness one. It's a little too quick to time out ATM
   for dev purposes"): how long the screen stays lit untouched, in minutes, a
   step each - and after the longest, never dark at all (0). */
static const uint8_t blank_steps[] = {1, 2, 5, 10, 30, 0};

/* Where the time kept stands among them: the step it is, or the next longer. */
static int blank_at(void) {
    int is = store_blank();
    for (int i = 0; i < (int)sizeof blank_steps - 1; i++)
        if (is != 0 && is <= blank_steps[i])
            return i;
    return (int)sizeof blank_steps - 1;
}

/* Its two buttons: a step sooner or later; kept as the brightness is. */
static void __attribute__((noinline)) blank_step(bool later) {
    int at = blank_at(), to = at + (later ? 1 : -1);
    if (to < 0 || to >= (int)sizeof blank_steps)
        return;
    store_set_blank(blank_steps[to]);
    home_blank(store_blank());
    bright_due = true;
    bright_at = make_timeout_time_ms(BRIGHT_SAVE_MS);
    bright_late_at = make_timeout_time_ms(SETTING_LATE_MS);
    if (store_blank())
        printf("screen: dark after %d min untouched (touched)\n", store_blank());
    else
        printf("screen: never made dark (touched)\n");
}
#endif

/* /touch: the touch panel tried out; /touch/aim: calibrated first;
   /touch/stop: over (delivery 80; touchtest.h). */
static err_t __attribute__((noinline)) answer_touch(void) {
    const char *r = conn.req + 10;       /* after "GET /touch" */
    if (strncmp(r, "/stop", 5) == 0) {
        bool was = touchtest_on();
        touchtest_stop();                /* the main loop shows the status again */
        return answer_text("200 OK", was ? "the touch test is over" : "no touch test is going");
    }
    if (!screen_on)
        return refuse("the screen did not start");
#if CARD
    if (code_on_screen())
        return refuse("a code is on the screen - try again when it is gone");
#endif
    touch_due = strncmp(r, "/aim", 4) == 0 ? TOUCH_AIM : TOUCH_TEST;
    return answer_text("200 OK", "the touch test is on the panel's screen; what it finds is in /log. /touch/aim "
                                 "calibrates the ResTouch's again; /touch/stop ends it, and two minutes untouched");
}
#endif

/* /resend says TCP's step; /resend/N sets it to N ms, until a restart
   (delivery 64). Not under a book: its waits are counted in steps. */
static err_t __attribute__((noinline)) answer_resend(void) {
    const char *r = conn.req + 11;       /* after "GET /resend" */
    char text[160];
    if (*r == '/') {
        char *end;
        unsigned long n = strtoul(r + 1, &end, 10);
        if (end == r + 1 || !strchr(" ?\r\n", *end) || n < TCP_STEP_MIN_MS || n > TCP_STEP_MAX_MS || n % 2u) {
            snprintf(text, sizeof text, "/resend/N: N in ms, even, %u to %u", TCP_STEP_MIN_MS, TCP_STEP_MAX_MS);
            return refuse(text);
        }
#if CARD
        if (card_stream_busy())
            return refuse("a book is being sent, or the card filled - try again after");
#endif
        if (n != tcp_step_ms)
            printf("resend: steps of %lu ms (were %u)\n", n, tcp_step_ms);
        tcp_step_ms = (unsigned int)n;
    }
    snprintf(text, sizeof text, "what is lost is sent again in steps of %u ms%s - /resend/N sets it, until a restart",
             tcp_step_ms, tcp_step_ms == TCP_STEP_MS ? " (as at the start)" : "");
    return answer_text("200 OK", text);
}

/* Starts /log: the ring's last bytes from the start of a whole line (the
   oldest, cut by the ring, left out); the main loop's pump sends them. */
static err_t __attribute__((noinline)) answer_log(void) {
    uint32_t end = log_written;
    uint32_t from = end > LOG_BYTES ? end - LOG_BYTES : 0;
    if (from > 0) {                      /* skip the cut line */
        while (from < end && log_ring[from % LOG_BYTES] != '\n')
            from++;
        if (from < end)
            from++;
    }
    log_from = from;
    log_len = end - from;
    conn.source = SRC_LOG;
    conn.total = log_len;
    conn.queued = 0;
    conn.acked = 0;
    char header[128];
    int len = snprintf(header, sizeof header,
                       "HTTP/1.0 200 OK\r\nContent-Type: text/plain\r\nContent-Length: %lu\r\n\r\n",
                       (unsigned long)log_len);
    if (len < 0 || len >= (int)sizeof header)
        return refuse("the answer's header did not fit");
    conn.header_len = (uint32_t)len;
    conn.started = true;
    conn.t0 = get_absolute_time();
    if (tcp_write(conn.pcb, header, (u16_t)len, TCP_WRITE_FLAG_COPY) != ERR_OK)
        return end_conn();
    return pump_log();
}

/* Gives lwIP the log's bytes, a piece of the ring at a time (no more
   than GRAB_IN_FLIGHT unacknowledged - gentle beside a book, as /grab).
   Lines printed meanwhile are left for the next /log; a part
   overwritten meanwhile (8 KB printed while it is sent) comes out
   garbled. */
static err_t pump_log(void) {
    while (conn.queued < conn.total) {
        if ((uint64_t)conn.header_len + conn.queued - conn.acked >= GRAB_IN_FLIGHT)
            break;
        u16_t room = tcp_sndbuf(conn.pcb);
        if (room == 0 || tcp_sndqueuelen(conn.pcb) >= TCP_SND_QUEUELEN - 1)
            break;
        uint32_t at = (log_from + (uint32_t)conn.queued) % LOG_BYTES;
        uint32_t n = (uint32_t)(conn.total - conn.queued);
        if (n > LOG_BYTES - at)
            n = LOG_BYTES - at;          /* to the ring's end, then from its start */
        if (n > room)
            n = room;
        if (tcp_write(conn.pcb, log_ring + at, (u16_t)n, TCP_WRITE_FLAG_COPY) != ERR_OK)
            break;
        conn.queued += n;
    }
    tcp_output(conn.pcb);
    return ERR_OK;
}

/* Gives lwIP as much of the body as its send buffer takes. Returns
   ERR_ABRT when the connection was aborted. */
static err_t pump(void) {
#if CARD
    if (conn.source == SRC_CARD)
        return pump_card();
#endif
#if SCREEN
    if (conn.source == SRC_GRAB)
        return pump_grab();
#endif
    if (conn.source == SRC_LOG)
        return pump_log();
    while (conn.queued < conn.total) {
#if CARD
        /* GENTLE BESIDE A BOOK (delivery 49): the owner's ResTouch log of
           2026-12-17 had lwIP short of memory (nomem 3594) only in the
           two columns where /1/draw's and /1/still's 1 MB ran beside a
           book - both sends' copies in lwIP's 48 KB heap; the /grabs
           beside it, held to GRAB_IN_FLIGHT, none. So the memory test is
           held the same while a link book goes (not during a fill: no
           network) - and its result line says so. */
        if (card_stream_busy() && !card_filling()) {
            conn.gentle = true;
            if ((uint64_t)conn.header_len + conn.queued - conn.acked >= GRAB_IN_FLIGHT)
                break;
        }
#endif
        u16_t room = tcp_sndbuf(conn.pcb);
        if (room == 0 || tcp_sndqueuelen(conn.pcb) >= TCP_SND_QUEUELEN - 1)
            break;
        uint32_t off = (uint32_t)(conn.queued % CHUNK);
        uint32_t n = CHUNK - off;
        if (n > room)
            n = room;
        if ((uint64_t)n > conn.total - conn.queued)
            n = (uint32_t)(conn.total - conn.queued);
        err_t e = tcp_write(conn.pcb, pattern + off, (u16_t)n, 0);
        if (e == ERR_MEM)
            break;                       /* full for now: tcp_sent calls again */
        if (e != ERR_OK) {
            printf("tcp_write failed: %d\n", e);
            return end_conn();
        }
        conn.queued += n;
    }
    tcp_output(conn.pcb);
    return ERR_OK;
}

/* Answers with a short text (status: "200 OK", "400 Bad Request"...),
   then closes once it is acknowledged. */
static err_t answer_text(const char *status, const char *body) {
    char text[300];
    int len = snprintf(text, sizeof text,
                       "HTTP/1.0 %s\r\nContent-Type: text/plain\r\n\r\n%s\n", status, body);
    if (len >= (int)sizeof text)
        len = (int)sizeof text - 1;
    conn.refused = true;
    conn.started = true;
    /* STALL_MS counts from here (delivery 60): after a card read longer
       than that the answer was given up as it was sent (the owner's
       /log 2026-12-18 11:54: five of eight /128/reads) */
    conn.moved_ms = to_ms_since_boot(get_absolute_time());
    conn.header_len = (uint32_t)len;
    if (tcp_write(conn.pcb, text, (u16_t)len, TCP_WRITE_FLAG_COPY) != ERR_OK)
        return end_conn();
    tcp_output(conn.pcb);
    return ERR_OK;
}

/* Answers a request that named an unknown word (or a mode or card this
   board lacks): a short text, then closed. */
static err_t refuse(const char *why) {
    printf("refused: %s\n", why);
    return answer_text("400 Bad Request", why);
}

#if CARD
/* SRC_READ: the card read on the board, a chunk each time round the
   main loop (lwIP and the WiFi still served between them). */
static struct {
    /* A read is going. */
    bool active;
    /* Bytes to read. */
    uint64_t total;
    /* Bytes read so far. */
    uint64_t done;
    /* When it began. */
    absolute_time_t t0;
    /* Through core 1's read-ahead (SRC_STREAM), not card_read. */
    bool stream;
} reading;

/* Reads the next chunk of a SRC_READ; at its end, the timing printed,
   shown and sent as the answer's text. Never inlined (delivery 51, as
   start_grab, answer_log, answer_format, answer_fill, pairing_request
   and report): a function's buffers are then on core 0's stack only
   while it runs - inlined, read_step's stood in main's frame for good,
   the answers' all together in start_answer's. */
static void __attribute__((noinline)) read_step(void) {
    if (!reading.active)
        return;
    const uint8_t *data;
    int n;
    if (reading.stream) {
        n = reading.done < reading.total ? card_stream_get(&data) : 0;
        if (n == 0 && reading.done < reading.total)
            return;                      /* core 1 still reading */
        if (n > 0)
            card_stream_release();
    } else {
        n = reading.done < reading.total ? card_read(&data) : 0;
    }
    if (n > 0) {
        reading.done += (uint64_t)n;
        if (reading.done < reading.total)
            return;
    }
    reading.active = false;
    if (reading.stream)
        card_stream_stop();
    else
        card_close();
    double secs = (double)absolute_time_diff_us(reading.t0, get_absolute_time()) / 1e6;
    double rate = secs > 0 ? (double)reading.done / secs / 1e6 : 0;
    char line[160];
    snprintf(line, sizeof line, "card %s: %llu bytes of %s in %.2f s = %.2f MB/s%s",
             reading.stream ? "stream (core 1, 32 KB)" : "read (core 0, 32 KB)",
             (unsigned long long)reading.done, card_file(), secs, rate,
             n < 0 ? " (stopped: a read failed)" : "");
    printf("%s\n", line);
#if SCREEN
    clear_results();
#endif
    if (reading.stream)
        stream_waits();
#if SCREEN
    snprintf(result_lines[0], SCREEN_LINE_LEN, "card %s %.2f MB/s", reading.stream ? "stream" : "read", rate);
    snprintf(result_lines[1], SCREEN_LINE_LEN, "%lu MB from the card",
             (unsigned long)(reading.done >> 20));
#endif
    if (conn.pcb)
        answer_text("200 OK", line);
    show_status("waiting");
}
#endif

#if CARD
/* The connection (conn.serial) that asked the pairing step going, 0 when
   none waits (delivery 51: the answer went to whatever connection was
   there at the step's end - into another request's answer when the PC
   that asked had gone). */
static uint32_t pair_asker;

/* A pairing step's end (link.h): its line answered to the PC waiting -
   only if it is still the connection that asked - and shown on the
   screen. */
static void pair_done(bool ok, const char *text) {
#if SCREEN
    clear_results();
    snprintf(result_lines[0], SCREEN_LINE_LEN, "%s", ok ? "pairing: ok" : "pairing: refused");
    snprintf(result_lines[1], SCREEN_LINE_LEN, "%.29s", text);
#endif
    if (conn.pcb && pair_asker != 0 && conn.serial == pair_asker)
        answer_text(ok ? "200 OK" : "409 Conflict", text);
    pair_asker = 0;
    show_status("waiting");
}

/* A book being sent by the link (link.h): its progress each second -
   "sending <name>", "312 / 797 MB 1.25 MB/s" - without waiting on the
   screen; at its end the rate and time, kept on the screen. */
static void book_done(const char *path, unsigned long long have, unsigned long long total,
                      double secs, bool done) {
#if SCREEN
    const char *name = strrchr(path, '/');
    name = name ? name + 1 : path;
    double rate = secs > 0 ? (double)have / secs / 1e6 : 0;
    char doing[SCREEN_LINE_LEN];
    if (!done) {
        snprintf(doing, sizeof doing, "sending %.21s", name);   /* 29 fit */
        char line[64];
        snprintf(line, sizeof line, "%llu / %llu MB %.2f MB/s", have >> 20, total >> 20, rate);
        clear_results();
        snprintf(result_lines[0], SCREEN_LINE_LEN, "%.29s", line);
        link_signs_t signs;
        graph_add(have, secs, graph_seen_now(&signs));
        seen_line(result_lines[1], SCREEN_LINE_LEN, &signs);
        graph_show(false);
        post_status(doing);
        return;
    }
    clear_results();
    link_signs_t signs;
    graph_add(have, secs, graph_seen_now(&signs));
    graph_show(true);                    /* kept on the screen until another result */
    char seen[SCREEN_LINE_LEN];
    seen_line(seen, sizeof seen, &signs);
    printf("seen: %s\n", seen);
    stream_waits();                      /* the stream is not started again until this returns */
    card_stream_stats_t st;
    card_stream_stats(&st);
    if (have < total) {                  /* the reader stopped (delivery 24) */
        char line[64];
        snprintf(line, sizeof line, "stopped at %llu / %llu MB", have >> 20, total >> 20);
        snprintf(result_lines[0], SCREEN_LINE_LEN, "%.29s", line);
        snprintf(result_lines[1], SCREEN_LINE_LEN, "%.2f MB/s for %.0f s", rate, secs);
    } else {
        snprintf(result_lines[0], SCREEN_LINE_LEN, "link book %.2f MB/s", rate);
        snprintf(result_lines[1], SCREEN_LINE_LEN, "%llu MB %.0f s card %.0f s", total >> 20,
                 secs, (double)st.read_us / 1e6);
    }
    memcpy(result_lines[3], seen, SCREEN_LINE_LEN);   /* delivery 25 */
    show_status("waiting");
#else
    (void)path;
    (void)have;
    (void)total;
    (void)secs;
    (void)done;
#endif
}

/* The PC's addresses for the link (/readers, /pair/N, /code/NNNNNN,
   /nick, /down, /up): true
   when the request was one of them (answered, or answered when the
   reader has). */
static bool __attribute__((noinline)) pairing_request(err_t *result) {
    const char *r = conn.req;
    static char text[600];
    /* /down, /up: the readers ignored, and not (delivery 60) */
    if (strncmp(r, "GET /down ", 10) == 0 || strncmp(r, "GET /up ", 8) == 0) {
        bool want = r[5] == 'd';
        link_set_down(want);
        *result = answer_text("200 OK", want ? "DOWN - readers are ignored until /up or a restart; this port goes on"
                                             : "up - the readers are answered");
        return true;
    }
    if (link_is_down() && (strncmp(r, "GET /readers ", 13) == 0 || strncmp(r, "GET /pair/", 10) == 0 ||
                           strncmp(r, "GET /code/", 10) == 0)) {
        *result = answer_text("409 Conflict", "the panel is down - /up first");
        return true;
    }
    if (strncmp(r, "GET /readers ", 13) == 0) {
        link_readers_text(text, sizeof text);
        *result = answer_text("200 OK", text);
        return true;
    }
    /* /nick shows the panel's name, nick and id; /nick/TEXT gives it the
       nick TEXT (%20 for a blank), /nick/ takes it away (delivery 56) */
    if (strncmp(r, "GET /nick", 9) == 0 && (r[9] == ' ' || r[9] == '/')) {
        if (r[9] == '/') {
            char nick[140];
            size_t n = 0;
            for (const char *p = r + 10; *p && *p != ' ' && *p != '?' && n < sizeof nick - 1; p++)
                nick[n++] = *p;
            nick[n] = '\0';
            if (!link_nick_set(nick)) {
                *result = answer_text("409 Conflict", "no nick kept - the link is not started (/log)");
                return true;
            }
        }
        link_names(text, sizeof text);
        *result = answer_text("200 OK", text);
        return true;
    }
    /* /library shows the card's library; /library/TEXT names it, /library/ takes
       the name away; /library-new: a new id for one whose file is damaged
       (delivery 117). On the card, so they need it */
    if (strncmp(r, "GET /library-new ", 17) == 0) {
        if (!cardlib_renew()) {
            *result = answer_text("409 Conflict", "nothing done - only for a card whose library file is damaged, "
                                                  "and while no book is being sent (/library, /log)");
            return true;
        }
        link_library_text(text, sizeof text);
        *result = answer_text("200 OK", text);
        return true;
    }
    if (strncmp(r, "GET /library", 12) == 0 && (r[12] == ' ' || r[12] == '/')) {
        if (r[12] == '/') {
            char name[140];
            size_t n = 0;
            for (const char *p = r + 13; *p && *p != ' ' && *p != '?' && n < sizeof name - 1; p++)
                name[n++] = *p;
            name[n] = '\0';
            if (!link_library_name(name)) {
                *result = answer_text("409 Conflict", "no name kept - no library is here, a book is being sent, or "
                                                      "the card could not be written (/log)");
                return true;
            }
        }
        link_library_text(text, sizeof text);
        *result = answer_text("200 OK", text);
        return true;
    }
    if (strncmp(r, "GET /pair/", 10) == 0) {
        int n = atoi(r + 10);
        conn.started = true;
        if (!link_pair_ask(n, pair_done)) {
            *result = answer_text("409 Conflict", "no such reader now (see /readers), or a step is going");
        } else {
            pair_asker = conn.serial;    /* answered when the reader has */
            *result = ERR_OK;
        }
        return true;
    }
    if (strncmp(r, "GET /code/", 10) == 0) {
        char code[16];
        size_t n = 0;
        for (const char *p = r + 10; *p >= '0' && *p <= '9' && n < sizeof code - 1; p++)
            code[n++] = *p;
        code[n] = '\0';
        conn.started = true;
        if (!link_pair_confirm(code, pair_done)) {
            *result = answer_text("409 Conflict", "ask a reader first (/pair/N), then type the code it shows");
        } else {
            pair_asker = conn.serial;
            *result = ERR_OK;
        }
        return true;
    }
    return false;
}

/* THE CARD WATCHED AND FORMATTED (delivery 39, the owner 2026-12-17
   13:36: books are put on the card on a computer, so it comes and goes;
   "detect non-Fat32 media being inserted and have the ability to format
   the card as Fat32 as this is something that Windows will not offer on
   larger cards"). */

/* The slot looked at this often, in ms, while a card is in use ... */
#define CARD_WATCH_MS 3000u
/* ... and while none is (delivery 124): one put in is to be seen at once. */
#define CARD_WAIT_MS 1000u
/* A code of /format's or /factory-reset's is good for this long, in ms. */
#define ASK_CODE_MS 60000u
/* The link is running (link_start answered; a card in or not since delivery
   117). */
static bool link_on;
/* When the slot was last looked at, in ms. */
static uint32_t card_watched_ms;
/* What the code on the screen is for: a code of one does not do the other. */
typedef enum {
    /* /format. */
    ASK_FORMAT = 0,
    /* /factory-reset (delivery 77). */
    ASK_FACTORY,
    /* /update (delivery 85). */
    ASK_UPDATE
} ask_t;
/* The code /format or /factory-reset put on the screen (4 digits; "" when
   none) - never printed or logged (CLAUDE.md: secrets, as a pairing code). */
static char ask_code[8];
/* What it is for. */
static ask_t ask_for;
/* The words it was shown behind ("FORMAT? code"), for the home screen. */
static const char *ask_words = "";
/* When it was shown, in ms. */
static uint32_t ask_code_ms;
/* A format is asked for (by /format/NNNN), done by the main loop. */
static bool format_due;
/* When it begins (time for the answer to go). */
static absolute_time_t format_at;
#if HOME
/* It was asked for at the panel ("Format Card", delivery 122). */
static bool format_touched;
#endif
/* When the fill's progress was last put on the screen, in ms. */
static uint32_t fill_shown_ms;

/* Starts the link. */
static void start_link(void) {
    char version[24];
    snprintf(version, sizeof version, "PicoPanel %d.%d.%d", PICOPANEL_MAJOR, PICOPANEL_MINOR,
             PICOPANEL_BUILD);
    link_on = link_start(version, book_done);
    if (link_on)
        printf("pairing from the PC: /readers, /pair/N, /code/NNNNNN on port %d; the panel's nick: /nick, "
               "/nick/TEXT; the card's library: /library, /library/TEXT; readers ignored: /down, /up\n", PORT);
#if SCREEN
    /* the nick given on the setup's page (delivery 68): the link's to keep */
    if (link_on) {
        const char *nick = setup_take_nick();
        if (nick[0] && !link_nick_set(nick))
            printf("the nick given in the setup could not be kept\n");
    }
#endif
}

/* The slot changed (card_watch, a format): said on the screen, and the
   link told - when it was only taken out too (delivery 117). */
static void card_changed(void) {
    char text[SCREEN_LINE_LEN];          /* the line's room; the log has it whole */
    snprintf(text, sizeof text, "card: %.*s", (int)(SCREEN_LINE_LEN - 7), card_state());
#if SCREEN
    clear_results();                     /* the other card's results and graph (delivery 60) */
#endif
    show_status(text);
    if (card_mounted())
        dates_due = true;                /* this card's files looked at too (delivery 57) */
    if (!link_on)
        start_link();
    else
        link_card_changed();
}

#if SCREEN
/* A code is on the screen - the format's, a reader's pairing, or the WiFi
   setup's (delivery 68): /grab would give it to anyone on the network (delivery 60). */
static bool code_on_screen(void) {
    return setup_shown() || link_code_shown() ||
           (ask_code[0] && to_ms_since_boot(get_absolute_time()) - ask_code_ms < ASK_CODE_MS);
}
#endif

/* Makes a code for what and shows it behind words ("FORMAT? code"); the one
   before is good for nothing any more. */
static void ask_show(ask_t what, const char *words) {
    snprintf(ask_code, sizeof ask_code, "%04lu", (unsigned long)(get_rand_32() % 10000u));
    ask_code_ms = to_ms_since_boot(get_absolute_time());
    ask_for = what;
    ask_words = words;
    char text[SCREEN_LINE_LEN];
    snprintf(text, sizeof text, "%s %s", words, ask_code);
#if SCREEN
    touchtest_stop();                    /* its code is to be read */
    if (screen_mode == SCREEN_OFF)
        screen_mode = SCREEN_STILL;      /* lit for it, as for a reader's */
#endif
    show_status(text);
}

/* Whether the digits at p are the code shown for what, and still good. ONE
   TRY: the code is gone after, right or wrong. */
static bool ask_same(ask_t what, const char *p) {
    char code[8];
    size_t n = 0;
    for (; *p >= '0' && *p <= '9' && n < sizeof code - 1; p++)
        code[n++] = *p;
    code[n] = '\0';
    bool same = ask_code[0] && ask_for == what &&
                to_ms_since_boot(get_absolute_time()) - ask_code_ms < ASK_CODE_MS && strcmp(code, ask_code) == 0;
    ask_code[0] = '\0';
    if (!same)
        show_status("waiting");
    return same;
}

/* /format: a code on the panel's screen; /format/NNNN with it erases the
   card and makes it FAT32 - only someone who sees the panel can. */
static err_t __attribute__((noinline)) answer_format(void) {
    const char *r = conn.req + 11;       /* after "GET /format" */
    if (*r != '/') {
        if (!card_in_slot())
            return refuse("no card in the slot");
        ask_show(ASK_FORMAT, "FORMAT? code");
        printf("format: asked - its code is on the panel's screen (%s now)\n", card_state());
        return answer_text("200 OK", "the code is on the panel's screen - /format/NNNN within 60 s "
                                     "ERASES THE CARD and makes it FAT32");
    }
    if (!ask_same(ASK_FORMAT, r + 1)) {
        printf("format: refused - the code was wrong or old\n");
        return answer_text("403 Forbidden", "wrong or old code - ask /format again");
    }
    if (card_stream_busy() || reading.active)
        return refuse("the card is busy - try again after");
    printf("format: confirmed - the card is erased and made FAT32\n");
    format_due = true;
    format_at = make_timeout_time_ms(300);
    return answer_text("200 OK", "formatting the card FAT32 - everything on it is erased; the board "
                                 "does not answer while it formats (a minute or so for 128 GB) - /log after");
}

#if SCREEN
/* The factory reset is asked for (by /factory-reset/NNNN), done by the main
   loop. */
static bool factory_due;
/* It is being done: this port takes no connection. */
static bool factory_going;
/* When it begins (time for the answer to go). */
static absolute_time_t factory_at;

/* /factory-reset: a code on the panel's screen; /factory-reset/NNNN with it
   makes the panel a new one (factory.h) - only someone who sees the panel can
   (delivery 77). */
static err_t __attribute__((noinline)) answer_factory(void) {
    const char *r = conn.req + 18;       /* after "GET /factory-reset" */
    const char *why = !screen_on ? "the screen did not start - the code could not be shown"
                      : format_due ? "the card is about to be formatted"
                      : reading.active ? "the card is busy - try again after"
                                       : factory_refused();
    if (why)
        return answer_text("409 Conflict", why);
    if (*r != '/') {
        ask_show(ASK_FACTORY, "FACTORY RESET? code");
        printf("factory reset: asked - its code is on the panel's screen\n");
        return answer_text("200 OK", "the code is on the panel's screen - /factory-reset/NNNN within 60 s ERASES the "
                                     "panel's WiFi networks, its name and its pairings; the card stays as it is");
    }
    if (!ask_same(ASK_FACTORY, r + 1)) {
        printf("factory reset: refused - the code was wrong or old\n");
        return answer_text("403 Forbidden", "wrong or old code - ask /factory-reset again");
    }
    printf("factory reset: confirmed\n");
    factory_due = true;
    factory_at = make_timeout_time_ms(300);
    return answer_text("200 OK", "resetting in 5 s - the panel then restarts into the WiFi's setup, its code to scan "
                                 "on its screen; pull the plug within the 5 s to stop it");
}

/* A moment of the main loop's least (factory.h). */
void factory_tick(void) {
    watch_feed();
    core0_at = CORE0_AT_LWIP;
    in_lwip = true;
    cyw43_arch_poll();
    in_lwip = false;
    core0_at = CORE0_AT_CARD;
    sleep_ms(1);
}

/* The restart into the setup (factory.h). */
void factory_restart(void) {
    usb_leave();
    watchdog_hw->scratch[0] = WHY_FACTORY;
    watchdog_reboot(0, 0, 0);
    for (;;)
        tight_loop_contents();
}

/* The factory reset, from the main loop. Back from it only when it stopped:
   the card looked at - another may be in. */
static void __attribute__((noinline)) do_factory(void) {
    factory_due = false;
    factory_going = true;
    touchtest_stop();
    const char *why = factory_reset();
    factory_going = false;
    card_changed();
    char text[SCREEN_LINE_LEN];
    snprintf(text, sizeof text, "%s", why);
    show_status(text);
}

/* ---- new firmware over the WiFi (delivery 85; update.h) -------------------- */

/* Wrong words taken before none is, until a restart: nobody on the network
   tries one after another. */
#define UPDATE_TRIES 5
/* What the writing waits, so that the answer goes out and the screen is read,
   in ms. */
#define UPDATE_WAIT_MS 2000u
/* A firmware on trial stays once it has been on the network this long, in ms. */
#define TRIAL_MS 15000u
/* ... and is given up when it has joined none this long after its start: the
   old one is started again. */
#define TRIAL_JOIN_MS 240000u
/* An image is here and good: written by the main loop. */
static bool update_due;
/* It is being written: this port takes no connection. */
static bool update_going;
/* Wrong words so far. */
static int update_wrong;
/* The main loop was entered at, in ms. */
static uint32_t joined_ms;
/* When the trial's end was last tried, in ms. */
static uint32_t trial_tried_ms;

/* Why none can be taken now; NULL: one can. */
static const char *update_busy(void) {
    return format_due || factory_due || update_due ? "the panel is about to do something else"
           : card_stream_busy() || reading.active  ? "the card is busy (a book to a reader, or a fill) - try again after"
                                                   : update_refused();
}

/* /update: what runs. With no word built in (wifi.cmake's UPDATE_KEY) a code
   is put on the screen too, good for one update. */
static err_t __attribute__((noinline)) answer_update(void) {
    char text[240];
    update_words(text, sizeof text - 90u);
    const char *why = update_busy();
    if (UPDATE_KEY[0] == '\0' && !why && screen_on) {
        ask_show(ASK_UPDATE, "UPDATE? code");
        strcat(text, ". Send one within 60 s: curl.exe -T PicoPanel.bin .../update/CODE (on the screen)");
    } else if (why) {
        size_t n = strlen(text);
        snprintf(text + n, sizeof text - n, ". No update now: %.60s", why);
    }
    return answer_text("200 OK", text);
}

/* At the start, for the log: what runs. */
static void __attribute__((noinline)) say_update(void) {
    char words[160];
    update_words(words, sizeof words);
    printf("update: %s\n", words);
}

/* Whether the word after "PUT /update/" is the one built in, or the code
   shown. */
static bool update_word(const char *p) {
    size_t n = strcspn(p, " ?\r\n");
    if (UPDATE_KEY[0] == '\0')
        return ask_same(ASK_UPDATE, p);
    return n == strlen(UPDATE_KEY) && memcmp(p, UPDATE_KEY, n) == 0;
}

/* The number after a header's name in the request; -1: not there. */
static long header_number(const char *name) {
    size_t n = strlen(name);
    for (const char *l = strstr(conn.req, "\r\n"); l; l = strstr(l + 2, "\r\n")) {
        size_t i = 0;
        while (i < n && (l[2 + i] | 0x20) == name[i])
            i++;
        if (i == n)
            return strtol(l + 2 + n, NULL, 10);
    }
    return -1;
}

/* PUT /update/KEY: whether the image may come. The bytes are update_take's. */
static err_t __attribute__((noinline)) start_update(void) {
    const char *why = update_busy();
    if (why)
        return answer_text("409 Conflict", why);
    if (update_wrong >= UPDATE_TRIES)
        return answer_text("403 Forbidden", "too many wrong words - not before a restart");
    if (!update_word(conn.req + 12)) {   /* after "PUT /update/" */
        update_wrong++;
        printf("update: refused - the word or code was wrong\n");
        return answer_text("403 Forbidden", UPDATE_KEY[0] ? "wrong - it is UPDATE_KEY in wifi.cmake"
                                                          : "wrong or old code - ask /update for one");
    }
    long len = header_number("content-length:");
    if (len <= 0)
        return answer_text("400 Bad Request", "send the file: curl.exe -T PicoPanel.bin .../update/KEY");
    if ((unsigned long)len > UPDATE_MAX)
        return answer_text("413 Too Large", "too long for a PicoPanel.bin - the .uf2, perhaps? Send the .bin beside it");
    printf("update: %ld bytes coming\n", len);
    conn.source = SRC_UPDATE;
    conn.started = true;
    conn.total = (uint64_t)len;
    conn.queued = 0;
    update_room();                       /* what was there is none any more */
    show_status("receiving an update");
    if (strstr(conn.req, "100-continue")) {   /* curl asks first; without it, it waits a second */
        static const char go[] = "HTTP/1.1 100 Continue\r\n\r\n";
        if (tcp_write(conn.pcb, go, sizeof go - 1, TCP_WRITE_FLAG_COPY) == ERR_OK)
            tcp_output(conn.pcb);
    }
    return ERR_OK;
}

/* The image is here: looked at, and answered. */
static err_t __attribute__((noinline)) update_here(void) {
    int build = 0;
    char text[160];
    const char *why = update_check((uint32_t)conn.total, &build);
    if (!why)
        why = update_busy();             /* a reader may have begun a book meanwhile */
    if (why) {
        printf("update: not taken - %s\n", why);
        show_status("update not taken - /log");
        return answer_text("409 Conflict", why);
    }
    printf("update: build %d is here and whole - written now\n", build);
    update_due = true;
    snprintf(text, sizeof text, "build %d is here and whole. The panel counts %d s (Cancel is on its screen), "
             "goes dark while it is written, then restarts; ask /update in a minute", build, COUNT_SECONDS);
    return answer_text("200 OK", text);
}

/* Bytes of the image from p, skip of them not (the request's). */
static err_t __attribute__((noinline)) update_take(const struct pbuf *p, uint16_t skip) {
    uint64_t left = conn.total - conn.queued;
    uint32_t n = (uint32_t)p->tot_len - skip;
    if (n > left)
        n = (uint32_t)left;
    if (n)
        pbuf_copy_partial(p, update_room() + conn.queued, (u16_t)n, skip);
    conn.queued += n;
    return conn.queued == conn.total ? update_here() : ERR_OK;
}

/* Broken off (above): nothing was written. */
static void __attribute__((noinline)) update_broken(void) {
    if (conn.source != SRC_UPDATE || !conn.started || conn.refused)
        return;
    printf("update: broken off after %llu of %llu bytes - nothing was written\n", (unsigned long long)conn.queued,
           (unsigned long long)conn.total);
    show_status("update broken off");
}

/* Writes it, from the main loop: as the factory reset, the readers told first
   and the screen dark. Back only when it could not. */
static void __attribute__((noinline)) do_update(void) {
    update_due = false;
    update_going = true;
    touchtest_stop();
    bool was_down = link_is_down();
    link_set_down(true);
    link_poll();
    screen_set_graph(NULL, NULL, 0, NULL, NULL);
    /* TEN SECONDS WITH "CANCEL" FIRST (count.h, delivery 105; the owner 2026-12-20
       21:10) - the image stays where it is and is not written; this firmware goes
       on, and another may be sent */
    if (!count_run("Update",
                   "New firmware is written. The screen goes dark for half a minute then: DO NOT PULL THE PLUG.",
                   COUNT_SECONDS, factory_tick)) {
        printf("update: CANCELLED at the panel - not written; this firmware goes on\n");
        link_set_down(was_down);
        update_going = false;
        show_status("update cancelled at the panel");
        return;
    }
    /* what the count's page says when its seconds are over (delivery 108; "UPDATING"
       in the timings' own lines until then - the owner 21:59) */
    count_say("Update", "Updating", "The screen goes dark for half a minute. DO NOT PULL THE PLUG.", UPDATE_WAIT_MS,
              factory_tick);
    screen_show(SCREEN_OFF, NULL, 0);    /* dark: the flash is written (store.h) */
    usb_leave();
    const char *why = update_write(pattern, factory_tick);   /* the pattern's 8 KB lent */
    for (uint32_t i = 0; i < CHUNK; i++)
        pattern[i] = (uint8_t)(i & 0xFF);
    usb_back();
    printf("update: NOT DONE - %s; this firmware goes on\n", why);
    link_set_down(was_down);
    update_going = false;
    if (screen_mode == SCREEN_OFF)
        screen_mode = SCREEN_STILL;
    show_status("update NOT done - /log");
}

/* The main loop's, while on trial: it stays once it has been on the network
   for TRIAL_MS, nothing being sent just then. */
static void __attribute__((noinline)) trial_step(uint32_t now) {
    if (now - joined_ms < TRIAL_MS || now - trial_tried_ms < 1000u || conn.pcb || card_stream_busy())
        return;
    trial_tried_ms = now;
    screen_show(SCREEN_OFF, NULL, 0);    /* dark for a blink: the flash is written (store.h) */
    bool good = update_confirm();
    if (good) {
        watchdog_hw->scratch[0] = 0;
        watchdog_hw->scratch[1] = 0;
    }
    printf("update: build %d %s\n", PICOPANEL_BUILD, good ? "works - it stays" : "could not be confirmed - again in 1 s");
    if (good) {
        /* which version, and what is new: its own page (home.h; delivery 112 -
           "updated" in the home screen's box before, "a little minimal") */
        char said[SCREEN_LINE_LEN];
        snprintf(said, sizeof said, "Updated to PicoPanel v%d.%d.%d", PICOPANEL_MAJOR, PICOPANEL_MINOR,
                 PICOPANEL_BUILD);
#if HOME
        home_updated();
#endif
        show_status(said);
    } else {
        show_status("waiting");
    }
}

/* While no network is joined yet: a trial that finds none is over. */
static void trial_no_net(void) {
    if (!update_trial() || joined_ms || to_ms_since_boot(get_absolute_time()) < TRIAL_JOIN_MS)
        return;
    printf("update: no network joined - back to the firmware before\n");
    usb_leave();
    watchdog_hw->scratch[0] = WHY_NO_NET;
    watchdog_reboot(0, 0, 0);
    for (;;)
        tight_loop_contents();
}

/* The same from the setup's page (setup.h): the link may not run yet, and the
   splash is what shows. */
const char *setup_factory_reset(void) {
    const char *why = factory_reset();
    dates_due = true;
    if (card_mounted())
        link_card_changed();
    return why;
}
#endif

/* /fill: the card filled to the brim with blocks each its own, checked
   on Windows by tools/verify_fill (delivery 43; card.h); /fill/stop
   stops it (/fill resumes). */
static err_t __attribute__((noinline)) answer_fill(void) {
    static char msg[200];                /* static: core 0's stack is 4 KB */
    if (strncmp(conn.req + 9, "/stop", 5) == 0) {
        if (!card_filling())
            return answer_text("200 OK", "no fill is going");
        card_fill_stop();
        show_status("fill stopped - /fill resumes");
        return answer_text("200 OK", "the fill stopped - /fill resumes it");
    }
    if (card_fill_start(msg, sizeof msg) != 0) {
        printf("fill: refused - %s\n", msg);
        return answer_text("409 Conflict", msg);
    }
    return answer_text("200 OK", msg);
}

/* The format, from the main loop: the screen says so, the watchdog is
   off (it takes longer than WATCH_MS), the WiFi is not served meanwhile. */
static void __attribute__((noinline)) do_format(void) {
    format_due = false;
#if HOME
    /* AT THE PANEL (delivery 122): ten seconds with "Cancel" first, as the
       factory reset; the readers told, so that none begins a book meanwhile;
       its own page says what is done, and "Settings" stands after */
    if (format_touched) {
        format_touched = false;
        touchtest_stop();
        bool was_down = link_is_down();
        link_set_down(true);
        link_poll();
        screen_set_graph(NULL, NULL, 0, NULL, NULL);
        bool go = count_run("Format Card", "EVERYTHING on the card goes.", COUNT_SECONDS, factory_tick);
        if (go) {
            printf("format: the seconds are over - the card is erased and made FAT32\n");
            count_say("Format Card", "Formatting", "A minute or so for a large card. LEAVE IT IN.", 500u, factory_tick);
            watchdog_disable();
            bool done = card_format();
            watch_start();
            card_changed();
            char say[110];
            if (done)
                snprintf(say, sizeof say, "The card is empty now, and FAT32.");
            else
                snprintf(say, sizeof say, "It was NOT done (%.40s). Is it locked, or worn out?", card_state());
            count_say("Format Card", done ? "Done" : "Failed", say, 4000u, factory_tick);
        } else {
            printf("format: CANCELLED at the panel - nothing was erased\n");
        }
        link_set_down(was_down);
        show_status("waiting");
        return;
    }
    home_to_details();                   /* the main loop stands still meanwhile: said on the spike's own
                                            screen, which is drawn at once (delivery 98) */
#endif
    show_status("FORMATTING the card...");
    watchdog_disable();
    bool ok = card_format();
    watch_start();
    card_changed();
    show_status(ok ? "card formatted FAT32" : "card format FAILED - /log");
}
#endif

/* The request is in: the screen set as asked, then the header goes out,
   then the body. */
static err_t start_answer(void) {
    uint32_t mb;
    int mode;
    source_t source;
    if (strncmp(conn.req, "GET /log", 8) == 0 && strchr(" ?\r\n", conn.req[8]))
        return answer_log();
    if (strncmp(conn.req, "GET /reset", 10) == 0 && strchr(" ?\r\n", conn.req[10]))
        return answer_reset();
#if SCREEN
    if (strncmp(conn.req, "GET /touch", 10) == 0 && strchr(" /?\r\n", conn.req[10]))
        return answer_touch();
    if (strncmp(conn.req, "GET /brightness", 15) == 0 && strchr(" /?\r\n", conn.req[15]))
        return answer_brightness();
    if (strncmp(conn.req, "GET /setup", 10) == 0 && strchr(" ?\r\n", conn.req[10]))
        return answer_setup();
#endif
    if (strncmp(conn.req, "GET /resend", 11) == 0 && strchr(" /?\r\n", conn.req[11]))
        return answer_resend();
    if (strncmp(conn.req, "GET /grab", 9) == 0 && strchr(" ?\r\n", conn.req[9])) {
#if SCREEN
        if (!screen_on)
            return refuse("the screen did not start - nothing to grab");
        return start_grab();
#else
        return refuse("no screen on this board's build");
#endif
    }
#if CARD
    if (strncmp(conn.req, "GET /format", 11) == 0 && strchr(" /?\r\n", conn.req[11]))
        return answer_format();
#if SCREEN
    if (strncmp(conn.req, "GET /factory-reset", 18) == 0 && strchr(" /?\r\n", conn.req[18]))
        return answer_factory();
    if (strncmp(conn.req, "GET /update", 11) == 0 && strchr(" ?\r\n", conn.req[11]))
        return answer_update();
    if (strncmp(conn.req, "PUT /update/", 12) == 0)
        return start_update();
#endif
    if (strncmp(conn.req, "GET /fill", 9) == 0 && strchr(" /?\r\n", conn.req[9]))
        return answer_fill();
    err_t pr;
    if (pairing_request(&pr))
        return pr;
#endif
    if (!parse_request(conn.req, &mb, &mode, &source) || (mode > SCREEN_OFF && !has_mode(mode))) {
        char why[160];
        snprintf(why, sizeof why, "modes here: %s%s (N in MB)", modes_text("N"),
                 CARD ? " /N/card /N/read /N/stream" : "");
        return refuse(why);
    }
    conn.source = source;
#if CARD
    /* the card asked first of all, before anything of it is opened
       (delivery 51: card_stream_busy now counts core 0's own read too, so
       it is asked before card_open) */
    if (source != SRC_MEMORY && card_stream_busy())
        return refuse("the card is in use (a book to a reader, or a fill) - try again after");
    if (source != SRC_MEMORY && !card_ready())
        return refuse("no card here, or no file on it to read");
    if (source == SRC_READ && !card_open())
        return refuse("the card's file could not be opened");
    if (source == SRC_READ || source == SRC_STREAM) {   /* the card alone: the main loop reads */
        uint64_t want = (uint64_t)mb * 1024 * 1024;
        if (!card_ready())
            return refuse("no card here, or no file on it to read");
        reading.total = want < card_file_size() ? want : card_file_size();
        reading.done = 0;
        reading.stream = source == SRC_STREAM;
        if (reading.stream && !card_stream_start(reading.total))
            return refuse("the card's file could not be opened");
        conn.started = true;
        char doing[SCREEN_LINE_LEN];
        snprintf(doing, sizeof doing, "reading %lu MB", (unsigned long)(reading.total >> 20));
#if HOME
        home_to_details();               /* a timing's lines are the spike's own screen's (delivery 98) */
#endif
        show_status(doing);
        reading.t0 = get_absolute_time();
        reading.active = true;
        return ERR_OK;
    }
#else
    if (source != SRC_MEMORY)
        return refuse("no card on this board's build");
#endif
    if (mode >= 0)
        screen_mode = (screen_mode_t)mode;

    conn.mb = mb;
    conn.total = (uint64_t)mb * 1024 * 1024;
#if CARD
    if (source == SRC_CARD) {
        if (conn.total > card_file_size())
            conn.total = card_file_size();   /* the file, no more */
        conn.avail = 0;
        if (!card_stream_start(conn.total))   /* core 1 starts reading ahead */
            return refuse("the card's file could not be opened");
        conn.stream_mine = true;         /* its own to stop from here (delivery 51) */
    }
#endif
    conn.queued = 0;
    conn.acked = 0;

    char doing[SCREEN_LINE_LEN];
    snprintf(doing, sizeof doing, "sending %lu MB%s", (unsigned long)(conn.total >> 20),
             source == SRC_CARD ? " (card)" : "");
#if HOME
    home_to_details();                   /* the spike's own screen, in the mode asked: it is what is timed */
#endif
    show_status(doing);                  /* before the clock starts */

    char header[160];
    int len = snprintf(header, sizeof header,
                       "HTTP/1.0 200 OK\r\nContent-Type: application/octet-stream\r\n"
                       "Content-Length: %llu\r\n\r\n",
                       (unsigned long long)conn.total);
    conn.header_len = (uint32_t)len;
    conn.started = true;
#if SCREEN
    conn.drawn0 = screen_frames_drawn();
    conn.fed0 = screen_frames_fed();
#endif
    conn.t0 = get_absolute_time();
    conn.acked_ms = to_ms_since_boot(conn.t0);
    if (tcp_write(conn.pcb, header, (u16_t)len, TCP_WRITE_FLAG_COPY) != ERR_OK) {
        printf("the header could not be sent\n");
        return end_conn();
    }
    return pump();
}

/* A timing is done and to be reported by the main loop (delivery 70: the
   signal is asked of the radio, not to be done inside lwIP); no new
   connection is taken until then (busy). */
static bool report_due;
/* When its last byte was acknowledged. */
static absolute_time_t report_end;

/* The timing is done: printed, and shown on the screen. The main loop's. */
static void __attribute__((noinline)) report(void) {
    int64_t us = absolute_time_diff_us(conn.t0, report_end);
    double secs = (double)us / 1e6;
    double rate = secs > 0 ? (double)conn.total / secs / 1e6 : 0;
    long rssi = (long)rssi_now();
    char screen_text[96] = "no screen";
#if SCREEN
    double drawn = secs > 0 ? (double)(screen_frames_drawn() - conn.drawn0) / secs : 0;
    double fed = secs > 0 ? (double)(screen_frames_fed() - conn.fed0) / secs : 0;
    if (screen_mode == SCREEN_OFF)
        snprintf(screen_text, sizeof screen_text, "screen off (%.1f frames/s fed)", fed);
    else if (screen_mode == SCREEN_STILL)
        snprintf(screen_text, sizeof screen_text, "screen still, %.1f frames/s fed", fed);
    else
        snprintf(screen_text, sizeof screen_text, "screen %s, %.1f pictures/s drawn, %.1f frames/s fed",
                 mode_names[screen_mode], drawn, fed);
    clear_results();
    snprintf(result_lines[0], SCREEN_LINE_LEN, "%lu MB%s %.2f MB/s %ld dBm",
             (unsigned long)(conn.total >> 20), conn.source == SRC_CARD ? " card" : "", rate, rssi);
    if (screen_mode == SCREEN_DRAW || screen_mode == SCREEN_HALF)
        snprintf(result_lines[1], SCREEN_LINE_LEN, "%s: %.1f drawn %.1f fed",
                 mode_names[screen_mode], drawn, fed);
    else
        snprintf(result_lines[1], SCREEN_LINE_LEN, "%s: %.1f fed", mode_names[screen_mode], fed);
#endif
    printf("%lu MB%s in %.2f s = %.2f MB/s (%.1f Mbit/s), rssi %ld dBm, %s%s\n",
           (unsigned long)(conn.total >> 20), conn.source == SRC_CARD ? " from the card" : "",
           secs, rate, rate * 8, rssi, screen_text,
           conn.gentle ? " - held gentle beside a book, not the WiFi's own speed" : "");
    printf("waits: steps of %u ms; silent %lu times, %.1f s, the longest %.2f s; resent %lu at once, %lu after "
           "waiting\n", tcp_step_ms, (unsigned long)conn.silences, (double)conn.silent_ms / 1e3,
           (double)conn.silent_max_ms / 1e3, (unsigned long)conn.resent_quick, (unsigned long)conn.resent_waited);
#if CARD
    if (conn.source == SRC_CARD)
        stream_waits();
#endif
    show_status("waiting");
}

/* lwIP: bytes acknowledged - more is given, or the timing is done. */
static err_t on_sent(void *arg, struct tcp_pcb *pcb, u16_t len) {
    (void)arg;
    (void)pcb;
    conn.acked += len;
    conn.moved_ms = to_ms_since_boot(get_absolute_time());
    if (conn.acked_ms != 0) {            /* a timing: how long since the last */
        uint32_t quiet = conn.moved_ms - conn.acked_ms;
        conn.acked_ms = conn.moved_ms;
        if (quiet >= SILENT_MS) {
            conn.silences++;
            conn.silent_ms += quiet;
            if (quiet > conn.silent_max_ms)
                conn.silent_max_ms = quiet;
        }
    }
#if CARD
    if (conn.stream_mine)                /* the card's buffers the reader has */
        card_stream_acked(conn.acked > conn.header_len ? conn.acked - conn.header_len : 0);
#endif
    if (conn.refused)
        return conn.acked >= conn.header_len ? end_conn() : ERR_OK;
    if (conn.source == SRC_UPDATE) {     /* "100 Continue" is there: the answer counts from here */
        conn.acked = 0;
        return ERR_OK;
    }
    if (conn.acked >= (uint64_t)conn.header_len + conn.total) {
        err_t e = end_conn();            /* closed first: the reader is done */
        if (conn.source == SRC_GRAB)
            printf("grab: sent\n");     /* a picture, not a timing */
        else if (conn.source != SRC_LOG) {
            report_end = get_absolute_time();
            report_due = true;
        }
        return e;
    }
    return pump();
}

/* lwIP: bytes came in - the request is gathered until its empty line. */
static err_t on_recv(void *arg, struct tcp_pcb *pcb, struct pbuf *p, err_t err) {
    (void)arg;
    if (p == NULL) {
        if (conn.started && !conn.refused &&
            conn.acked < (uint64_t)conn.header_len + conn.total)
            printf("closed by the other end after %llu bytes\n",
                   (unsigned long long)conn.acked);
        return end_conn();
    }
    if (err != ERR_OK) {
        pbuf_free(p);
        return ERR_OK;
    }
    conn.moved_ms = to_ms_since_boot(get_absolute_time());
    uint16_t skip = 0;                   /* the request's own bytes in this packet */
    if (!conn.started) {
        size_t had = conn.req_len;
        size_t room = sizeof conn.req - 1 - conn.req_len;
        size_t take = p->tot_len < room ? p->tot_len : room;
        pbuf_copy_partial(p, conn.req + conn.req_len, (u16_t)take, 0);
        conn.req_len += take;
        conn.req[conn.req_len] = '\0';
        const char *end = strstr(conn.req, "\r\n\r\n");
        if (end)
            skip = (uint16_t)((size_t)(end + 4 - conn.req) - had);
    }
    tcp_recved(pcb, p->tot_len);
    err_t result = ERR_OK;
    if (!conn.started &&
        (strstr(conn.req, "\r\n\r\n") || strstr(conn.req, "\n\n") ||
         conn.req_len == sizeof conn.req - 1))
        result = start_answer();
#if SCREEN && CARD
    /* new firmware (delivery 85): all after the request's empty line */
    if (result == ERR_OK && conn.pcb && conn.source == SRC_UPDATE && !conn.refused)
        result = update_take(p, skip);
#else
    (void)skip;
#endif
    pbuf_free(p);
    return result;
}

/* lwIP: the connection is gone (reset, timed out); its pcb is freed. */
static void on_err(void *arg, err_t err) {
    (void)arg;
#if CARD
    if (conn.stream_mine)                /* its own stream only (delivery 51) */
        card_stream_stop();
    conn.stream_mine = false;
#endif
    update_broken();
    printf("dropped (lwIP error %d) after %llu bytes\n", err,
           (unsigned long long)conn.acked);
    conn.pcb = NULL;
}

/* True while a connection is being answered, or the card read for a
   /N/read (the main loop's): no new connection is taken meanwhile. */
static bool busy(void) {
#if CARD
    if (reading.active)
        return true;
#if SCREEN
    if (factory_going || update_due || update_going)
        return true;
#endif
#endif
    return conn.pcb != NULL || report_due;
}

/* lwIP: a reader connects - taken when no other is being answered. */
static err_t on_accept(void *arg, struct tcp_pcb *pcb, err_t err) {
    (void)arg;
    if (err != ERR_OK || pcb == NULL)
        return ERR_VAL;
    if (busy()) {
        tcp_abort(pcb);                  /* one at a time */
        return ERR_ABRT;
    }
    memset(&conn, 0, sizeof conn);
    conn.pcb = pcb;
    conn.serial = ++conn_count;
    conn.moved_ms = to_ms_since_boot(get_absolute_time());
    tcp_arg(pcb, NULL);
    tcp_recv(pcb, on_recv);
    tcp_sent(pcb, on_sent);
    tcp_err(pcb, on_err);
    return ERR_OK;
}

/* Starts the screen, joins the WiFi, listens, and runs lwIP. */
#if HOME
/* ---- the home screen (delivery 98; home.h) --------------------------------- */

/* A timing of this port's goes on, or its result is not said yet: the screen
   stays as the timing set it. */
static bool timing_going(void) {
    return (conn.pcb && conn.started && !conn.refused && (conn.source == SRC_MEMORY || conn.source == SRC_CARD)) ||
           reading.active || report_due;
}

/* What the home screen says, written where it reads it: the link's part, the
   time, the address, the signal as the main loop last read it, what the panel
   does beside sending, a code to be read. */
/* Why the factory reset cannot be done from the panel now; NULL: it can
   (answer_factory's reasons, but for the screen's). */
static const char *panel_factory_why(void) {
    return format_due || factory_due || update_due ? "The panel is about to do something else."
           : reading.active ? "The card is busy. Try again after."
                            : factory_refused();
}

/* Why the card cannot be formatted from the panel now; NULL: it can (as
   answer_format; a book being sent too: its reader would lose it). */
static const char *panel_format_why(void) {
    return !card_in_slot() ? "Put a card in the slot first."
           : format_due || factory_due || update_due ? "The panel is about to do something else."
           : card_stream_busy() || reading.active || link_serving() || link_playing()
               ? "The card is busy: a reader has a book from it. Try again after."
               : NULL;
}

static void __attribute__((noinline)) home_fill(void) {
    home_facts_t *f = home_facts();
    memset(f, 0, sizeof *f);
    link_home(&f->link);
    /* "Settings" (menu.c, delivery 103): the brightness, "About"'s lines, and why
       the factory reset cannot be done */
    menu_facts_t *m = menu_facts();
    const char *why = panel_factory_why();
    uint32_t up_min = to_ms_since_boot(get_absolute_time()) / 60000u;
    memset(m, 0, sizeof *m);
    m->bright = store_bright();
    m->blank = store_blank();
    m->blank_least = blank_at() == 0;
    m->blank_most = blank_at() == (int)sizeof blank_steps - 1;
    home_blank(store_blank());
    snprintf(m->about[0], MENU_LINE, "PicoPanel %d.%d.%d", PICOPANEL_MAJOR, PICOPANEL_MINOR, PICOPANEL_BUILD);
    snprintf(m->about[1], MENU_LINE, "%.39s", f->link.name);
    snprintf(m->about[2], MENU_LINE, "%.39s", BOARD_NAME);
    snprintf(m->about[3], MENU_LINE, "http://%.15s:%d", ip_text[0] ? ip_text : "-", PORT);
    if (f->link.books == 1)
        snprintf(m->about[4], MENU_LINE, "1 book on the card");
    else
        snprintf(m->about[4], MENU_LINE, "%d books on the card", f->link.books);
    snprintf(m->about[5], MENU_LINE, "Up %lu h %02lu min", (unsigned long)(up_min / 60u),
             (unsigned long)(up_min % 60u));
    snprintf(m->reset_why, sizeof m->reset_why, "%s", why ? why : "");
    if (card_mounted())                  /* "Format Card" (delivery 122): what would go */
        snprintf(m->card, sizeof m->card, "The card is %.24s, with %d book%s.", card_state(), f->link.books,
                 f->link.books == 1 ? "" : "s");
    else
        snprintf(m->card, sizeof m->card, "The slot: %.47s.", card_state());
    why = panel_format_why();
    snprintf(m->format_why, sizeof m->format_why, "%s", why ? why : "");
    char hhmm[24];
    clock_format(time_us_64(), false, hhmm, sizeof hhmm);   /* "22:16:05" - "" before NTP */
    hhmm[5] = '\0';
    snprintf(f->clock, sizeof f->clock, "%.5s", hhmm);
    snprintf(f->wifi, sizeof f->wifi, "%s", ip_text[0] ? ip_text : "not joined");
    f->bars = last_rssi == 0 ? 0 : last_rssi >= -55 ? 4 : last_rssi >= -65 ? 3 : last_rssi >= -75 ? 2 : 1;
    f->bright = store_bright();
    f->blind = touch_blind();
    bool asked = ask_code[0] && to_ms_since_boot(get_absolute_time()) - ask_code_ms < ASK_CODE_MS;
    if (asked) {                         /* /format's, /factory-reset's, /update's */
        snprintf(f->code, sizeof f->code, "%s", ask_code);
        snprintf(f->code_what, sizeof f->code_what, "%s", ask_words);
    } else if (f->link.code[0]) {        /* a reader's, as it writes them: "123 456" */
        f->code_refuse = true;           /* "Refuse" under it (delivery 100) */
        if (strlen(f->link.code) == 6)
            snprintf(f->code, sizeof f->code, "%.3s %.3s", f->link.code, f->link.code + 3);
        else
            snprintf(f->code, sizeof f->code, "%s", f->link.code);
        snprintf(f->code_what, sizeof f->code_what, "Type this on %s", f->link.code_for);
    }
    /* not what the rows above say already, nor a code's line */
    if (!asked && strcmp(last_doing, "waiting") != 0 && strncmp(last_doing, "sending ", 8) != 0 &&
        strncmp(last_doing, "card: ", 6) != 0 &&
        (strncmp(last_doing, "books: ", 7) != 0 || strstr(last_doing, "FAILED")))
        snprintf(f->doing, sizeof f->doing, "%s", last_doing);
}
#endif

/* ---- the time (delivery 30) ---------------------------------------------- */

#if CARD
/* THE CARD'S FILES DATED (delivery 51, the code review): FatFs asks the
   vendored driver for the time (get_fattime, my_rtc.c), which reads the
   SDK's always-on timer - never started here, so it answered 0: every
   file the panel wrote had no date, and every card of one size made by
   /format the same volume serial number (FatFs makes it from the size
   and the time). NTP's time now starts that timer, and sets it again at
   each answer. Local time, as FAT keeps it: the C library's zone is set
   to clock.h's rule at the start (main). */
static void card_clock_set(unsigned long secs, unsigned long us) {
    struct timespec ts = {.tv_sec = (time_t)secs, .tv_nsec = (long)us * 1000L};
    if (aon_timer_is_running())
        aon_timer_set_time(&ts);
    else
        aon_timer_start(&ts);
}
#endif

/* lwIP's SNTP has the time (lwipopts.h): kept by clock.c against the
   board's count since power-on; said on the serial port the first time
   and when it moved more than a second. */
void picopanel_time_set(unsigned long secs, unsigned long us) {
#if CARD
    card_clock_set(secs, us);            /* the card's files dated (delivery 51) */
#endif
    uint64_t now = time_us_64();
    char before[40];
    clock_format(now, true, before, sizeof before);
    bool first = !clock_known();
    clock_set((uint64_t)secs * 1000000u + us, now);
    char text[40];
    clock_format(now, true, text, sizeof text);
    if (first)
        printf("time: %s (NTP, pool.ntp.org)\n", text);
    else if (strcmp(before, text) != 0)
        printf("time: %s (NTP again; it was %s)\n", text, before);
}

/* Starts asking for the time, once the WiFi is joined. */
static void time_start(void) {
    sntp_setoperatingmode(SNTP_OPMODE_POLL);
    sntp_setservername(0, "pool.ntp.org");
    sntp_init();
}

/* ---- connecting to the WiFi (deliveries 18 - 19) -------------------------- */

/* How long the link may be down while running before it is joined
   again, in ms (a moment's drop is the driver's to mend). */
#define LINK_LOST_MS 5000

/* A status line, on the serial port and under the splash's shelf. */
static void splash_status(const char *fmt, ...) {
    char text[SCREEN_LINE_LEN];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(text, sizeof text, fmt, ap);
    va_end(ap);
    printf("%s\n", text);
#if SCREEN
    if (screen_on)
        screen_splash(text);
#endif
}

#if SCREEN
/* The watchdog fed while a join or the setup goes on (setup.h). */
void setup_tick(void) {
    core0_at = CORE0_AT_WIFI;
#if CARD
    trial_no_net();
#endif
    watch_feed();
}

/* A line for the log and the splash (setup.h). */
void setup_status(const char *text) {
    splash_status("%s", text);
}

/* The zone kept in flash - the UK's when none is - taken up by the clock and
   by the C library, whose local time dates the card's files (setup.h). */
void setup_zone_changed(void) {
    const char *rule = store_zone()[0] ? store_zone() : CLOCK_TZ_UK;
    bool good = clock_set_zone(rule);
    setenv("TZ", good ? rule : CLOCK_TZ_UK, 1);
    tzset();
    printf("time zone: %s\n", good ? rule : CLOCK_TZ_UK);
}
#endif

/* The access point joined, for the log (delivery 61: the owner's Presto
   switched off and on in one place gave "a wide range" - one access
   point or two?): its channel and the last two bytes of its address -
   enough to tell two apart, not which it is (nor where). */
static void ap_words(char *out, size_t cap) {
    uint32_t ch[3] = {0, 0, 0};          /* the driver's: in use, aimed at, scanning */
    uint8_t b[6] = {0, 0, 0, 0, 0, 0};
    if (cyw43_ioctl(&cyw43_state, CYW43_IOCTL_GET_CHANNEL, sizeof ch, (uint8_t *)ch, CYW43_ITF_STA) != 0)
        ch[0] = 0;
    if (cyw43_wifi_get_bssid(&cyw43_state, b) != 0)
        memset(b, 0, sizeof b);
    snprintf(out, cap, "channel %lu, access point ..%02x:%02x", (unsigned long)ch[0], b[4], b[5]);
}

/* Joins the network (setup.c: those known, or one set from a phone), then
   the power saving off (it costs the speed measured) and the address kept.
   again: the link was lost while running. ask: the setup first (/setup). */
static void join_wifi(bool again, bool ask) {
#if SCREEN
    touchtest_stop();                    /* the splash and the setup's codes are shown */
    setup_join(again, ask);
#else
    (void)ask;                           /* no screen, no setup: the built-in network until it is joined */
    do {
        splash_status(again ? "WiFi lost - reconnecting" : "Connecting to WiFi");
        watch_feed();
    } while (cyw43_arch_wifi_connect_timeout_ms(WIFI_SSID, WIFI_PASSWORD, CYW43_AUTH_WPA2_AES_PSK,
                                                WATCH_MS / 2u) != 0);
#endif
    cyw43_wifi_pm(&cyw43_state, CYW43_NONE_PM);
    struct netif *nif = &cyw43_state.netif[CYW43_ITF_STA];
    snprintf(ip_text, sizeof ip_text, "%s", ip4addr_ntoa(netif_ip4_addr(nif)));
    char ap[40];
    ap_words(ap, sizeof ap);
    printf("joined: %s, rssi %ld dBm, %s\n", ip_text, (long)rssi_now(), ap);
}

int main(void) {
    log_start();                         /* the log kept over a /reset, or emptied */
    bool crash_noted = crash_start();    /* a crash restarts the board (delivery 35) */
    stack_guard();                       /* core 0's stack overflowing is a crash (delivery 51) */
    stdio_init_all();
    stdio_set_driver_enabled(&log_driver, true);   /* every line kept for /log too */
    /* the old firmware after a new one's trial: the ring may be elsewhere */
    bool after_trial = watchdog_caused_reboot() &&
                       (watchdog_hw->scratch[0] == WHY_TRIAL || watchdog_hw->scratch[0] == WHY_NO_NET);
    if (log_kept || after_trial) {
        static char why[200];            /* static: core 0's stack is 4 KB */
        restart_why(why, sizeof why);
        printf("\n---- %s - the lines above kept ----\n", why);
    } else {
        printf("\n---- started ----\n");
    }
    core0_at = CORE0_AT_START;
    if (!crash_noted)
        printf("the vector table is not in SRAM - a crash will not restart the board\n");
    for (uint32_t i = 0; i < CHUNK; i++)
        pattern[i] = (uint8_t)(i & 0xFF);

#if SCREEN && CARD
    update_start();                      /* which copy runs; a trial's time begins (delivery 85) */
    if (update_trial()) {
        watchdog_hw->scratch[0] = WHY_TRIAL;
        watchdog_hw->scratch[1] = PICOPANEL_BUILD;
    }
    const int terminal = update_trial() ? 0 : 50;   /* its time is not spent waiting */
#else
    const int terminal = 50;
#endif
    /* Up to 5 s for a terminal on USB serial, so the first lines are seen. */
    for (int i = 0; i < terminal && !stdio_usb_connected(); i++)
        sleep_ms(100);
    printf("\nPicoPanel %d.%d.%d on %s, %lu MHz\n", PICOPANEL_MAJOR,
           PICOPANEL_MINOR, PICOPANEL_BUILD, BOARD_NAME,
           (unsigned long)(clock_get_hz(clk_sys) / 1000000u));

#if SCREEN && CARD
    say_update();
#endif

#if LWIP_IN_PSRAM
    /* lwIP's buffers are in PSRAM here (lwipopts.h): without it, stop. */
    if (!psram_is_available()) {
        printf("no PSRAM found - lwIP's buffers are there: stopped\n");
        return 1;
    }
#endif
#if SCREEN
    store_load();                        /* the networks known and the zone (delivery 68) */
    printf("store: %d networks kept in the board's flash%s\n", store_count(),
           store_emptied() ? " - emptied: the setup comes first" : "");
    setup_wanted = setup_wanted || store_emptied();
    setup_zone_changed();                /* FAT's dates are local (delivery 51) */
    screen_set_brightness(store_bright());   /* the splash too (delivery 87) */
#endif
#if CARD
    card_bus_init();                     /* the ResTouch's LCD shares the card's SPI (delivery 47) */
#endif
#if SCREEN
    /* The screen first: on the Presto its PIO block is taken before the
       WiFi's driver picks one. */
    {
        screen_on = screen_start();      /* the splash, until the WiFi is joined */
        if (screen_on) {
            screen_mode = SCREEN_STILL;
            printf("screen: %s\n", screen_name());
#if SCREEN_PRESTO
            uint32_t f0 = screen_frames_fed();
            sleep_ms(1000);
            printf("screen started (still): %lu frames fed in 1 s\n",
                   (unsigned long)(screen_frames_fed() - f0));
#else
            printf("screen started (still): %lu picture sent\n",
                   (unsigned long)screen_frames_fed());
#endif
        }
    }
#endif

#if CARD
    /* The card: mounted, its biggest file found, before the WiFi. */
    if (!card_start())
        printf("card: /N/card and /N/read will be refused\n");
#endif

    watch_start();                       /* from here a stop restarts the board (delivery 35) */
#if CARD
    sqlport_set_tick(watch_feed);        /* SQLite's long writes feed it (delivery 46) */
#endif
    if (cyw43_arch_init_with_country(CYW43_COUNTRY_UK) != 0) {
        splash_status("WiFi chip did not start");
        printf("the WiFi chip did not start - restarting in %u s\n", WATCH_MS / 1000u);
        start_failed();
    }
    cyw43_arch_lwip_begin();
    sys_timeout(tcp_step_ms / 2u, tcp_clock, NULL);   /* TCP's clock (delivery 64) */
    cyw43_arch_lwip_end();
    cyw43_arch_enable_sta_mode();
    join_wifi(false, setup_wanted);      /* until it is joined (2.4 GHz only) */
    time_start();                        /* the time by NTP (delivery 30) */
    printf("in PowerShell:  curl.exe -o NUL -w \"%%{speed_download} B/s`n\" "
           "http://%s:%d/64%s\n", ip_text, PORT, screen_on ? "/still" : "");
    if (screen_on)
        printf("the screen's modes: %s\n", modes_text("64"));
#if CARD
    if (card_ready())
        printf("the card: /64/card (sent), /64/read (read on the board only)\n");
#endif

    struct tcp_pcb *listener = tcp_new_ip_type(IPADDR_TYPE_ANY);
    if (listener == NULL || tcp_bind(listener, IP_ANY_TYPE, PORT) != ERR_OK) {
        printf("port %d could not be taken - restarting in %u s\n", PORT, WATCH_MS / 1000u);
        start_failed();
    }
    listener = tcp_listen_with_backlog(listener, 1);
    tcp_accept(listener, on_accept);
#if CARD
    start_link();                        /* a card in or not (delivery 117) */
    if (!card_mounted())
        printf("card: %s - it is looked for every %u s; /format makes one FAT32\n", card_state(),
               CARD_WAIT_MS / 1000u);
#endif
#if SCREEN
    if (screen_on)
        signal_take();                   /* the first; the main loop's from here on */
#endif
#if HOME
    if (screen_on) {
        home_start();                    /* the home screen from here (delivery 98): the loop's first step draws it */
        home_blank(store_blank());       /* how long it stays lit untouched ("Screen Blank", delivery 112) */
    }
#endif
    show_status("waiting");

    /* lwIP and the WiFi driver run here, as fast as the loop goes; and a
       card read (/N/read), a chunk at a time. */
    uint32_t link_ok_ms = to_ms_since_boot(get_absolute_time());
    uint32_t link_checked_ms = link_ok_ms;
#if SCREEN
    bool touch_was = false;              /* the touch test went on the last time round */
    uint32_t clock_checked_ms = 0;       /* the screen's clock, looked at each second */
    char clock_shown[8] = "";
    uint32_t signal_checked_ms = 0;      /* the signal, read each second */
#if CARD
    uint32_t panel_checked_ms = 0;       /* the panel's line, looked at 4 times a second */
    uint32_t home_filled_ms = 0;         /* the home screen's facts, written 4 times a second */
#endif
#endif
#if SCREEN && CARD
    joined_ms = link_ok_ms ? link_ok_ms : 1u;
#endif
    while (true) {
        watch_feed();
        core0_at = CORE0_AT_LWIP;
        in_lwip = true;                  /* its timers' callbacks too */
        cyw43_arch_poll();
        in_lwip = false;
        watch_quick();
        if (report_due) {
            report();
            report_due = false;
        }
        if (packets_inside) {            /* something asked the radio from inside lwIP */
            printf("wifi: %lu packets came inside another - dropped\n", (unsigned long)packets_inside);
            packets_inside = 0;
        }
#if SCREEN
        core0_at = CORE0_AT_CLOCK;
        /* the clock on the screen's top line kept to the minute while
           nothing else draws it (delivery 30); a book's progress does */
        if (screen_on && clock_known() &&
            to_ms_since_boot(get_absolute_time()) - clock_checked_ms >= 1000u) {
            clock_checked_ms = to_ms_since_boot(get_absolute_time());
            char hhmm[24];
            clock_format(time_us_64(), false, hhmm, sizeof hhmm);
            hhmm[5] = '\0';
            bool busy = conn.pcb != NULL;
#if CARD
            busy = busy || card_stream_busy() || reading.active;
#endif
            if (strcmp(hhmm, clock_shown) != 0 && !busy) {
                memcpy(clock_shown, hhmm, sizeof clock_shown);
                post_status(last_doing);
            }
        }
        /* the signal read each second and drawn when it changed, while
           nothing is sent or read (delivery 61) - with the screen on */
        if (screen_on && screen_mode != SCREEN_OFF &&
#if HOME
            !home_dark() &&              /* dark, nothing is asked of the radio for the screen (delivery 98) */
#endif
            to_ms_since_boot(get_absolute_time()) - signal_checked_ms >= 1000u) {
            signal_checked_ms = to_ms_since_boot(get_absolute_time());
            bool idle = conn.pcb == NULL;
#if CARD
            idle = idle && !card_stream_busy() && !reading.active;
#endif
            if (idle) {
                signal_take();
                char line[SCREEN_LINE_LEN];
                signal_line(line, sizeof line);
                if (strcmp(line, signal_shown) != 0)
                    post_status(last_doing);
            }
        }
#if CARD
        /* the panel's line drawn again when it changed (a code to type, a
           card, /down, a nick, the books counted - delivery 60), looked at
           4 times a second; a code at once even beside a timing, and the
           screen lit for it */
        if (screen_on && to_ms_since_boot(get_absolute_time()) - panel_checked_ms >= 250u) {
            panel_checked_ms = to_ms_since_boot(get_absolute_time());
            char line[SCREEN_LINE_LEN];
            link_panel_line(line, sizeof line);
            if (strcmp(line, panel_shown) != 0 && (conn.pcb == NULL || link_code_shown())) {
                if (screen_mode == SCREEN_OFF && link_code_shown())
                    screen_mode = SCREEN_STILL;
                post_status(last_doing);
            }
        }
#endif
#endif
#if SCREEN
        /* the touch test (delivery 80): a code to be read off the screen ends
           it, and the status is shown again when it is over */
        if (touch_due != TOUCH_NO) {
            const char *why = touchtest_start(touch_due == TOUCH_AIM);
            touch_due = TOUCH_NO;
            if (why)
                show_status("no touch chip - /log");
        }
        if (touch_was || touchtest_on()) {
#if CARD
            if (touchtest_on() && code_on_screen())
                touchtest_stop();
#endif
            touchtest_step();
            touch_was = touchtest_on();
            if (!touch_was) {
                if (screen_mode == SCREEN_OFF)
                    screen_mode = SCREEN_STILL;
                show_status(last_doing);
            }
        }
#endif
#if HOME
        /* THE HOME SCREEN (delivery 98; home.h): the panel read for a touch,
           the screen dark while a reader is sent something and after two
           minutes untouched, its picture kept up. Not while the touch test has
           the screen. */
        if (screen_on && !touchtest_on()) {
            uint32_t ms = to_ms_since_boot(get_absolute_time());
            /* its facts, dark too: what a touch or a code lights is then a
               quarter of a second old at most */
            if (home_front() && ms - home_filled_ms >= 250u) {
                home_filled_ms = ms;
                home_fill();
            }
            home_offer(card_offer());    /* a card not read: "Format Card" by itself (delivery 123) */
            switch (home_step(link_serving() || link_playing(), code_on_screen() || timing_going())) {
            case HOME_DETAILS:           /* the spike's own screen: lit, in a mode that shows it */
                if (screen_mode == SCREEN_OFF)
                    screen_mode = SCREEN_STILL;
                show_status(last_doing);
                break;
            case HOME_DIMMER:
                bright_step(false);
                break;
            case HOME_BRIGHTER:
                bright_step(true);
                break;
            case HOME_SOONER:            /* "Screen Blank" (delivery 112) */
                blank_step(false);
                break;
            case HOME_LATER:
                blank_step(true);
                break;
            case HOME_REFUSE:            /* a reader's code, refused at the panel (delivery 100) */
                link_pair_refuse();
                break;
            case HOME_FACTORY:           /* "Reset" touched under "Factory Reset" (delivery 103): who touches
                                            the panel sees it - no code is asked, as /factory-reset's is */
                if (panel_factory_why() == NULL) {
                    printf("factory reset: asked for at the panel (Settings, System, Factory Reset)\n");
                    factory_due = true;  /* its ten seconds with "Cancel" (count.h) come first; cancelled or
                                            stopped, "Settings" is drawn again, at "System" (show_status) */
                    factory_at = make_timeout_time_ms(300);
                }
                break;
            case HOME_FORMAT:            /* "Format" touched under "Format Card" (delivery 122): the same */
                if (panel_format_why() == NULL) {
                    printf("format: asked for at the panel (Format Card)\n");
                    format_touched = true;
                    format_due = true;
                    format_at = make_timeout_time_ms(300);
                }
                break;
            default:
                break;
            }
        }
#endif
#if SCREEN
        if (bright_due && !touchtest_on() && (reset_due || time_reached(bright_at)) && conn.pcb == NULL
#if CARD
            && !card_stream_busy() && !reading.active && !code_on_screen()
#endif
#if HOME
            /* no blink at who set it (98) - and not in the 3 s before the screen comes
               back after a reader (99: the owner's ResTouch stayed dark then, the one
               time this was written just before) */
            && (reset_due || ((home_resting() || time_reached(bright_late_at)) && !link_serving()))
#endif
        )
            bright_save();
#if CARD
        /* a pairing, the nick, a new panel's id: at once, but not while core 1
           reads the card (it must stand still), nor over a code or a timing. A
           sound that plays has minutes ahead and does not notice */
        if (link_save_due() && !card_stream_busy() && !reading.active && !touchtest_on() &&
            (reset_due || (conn.pcb == NULL && !code_on_screen())))
            ident_write();
#endif
#endif
        if (reset_due && time_reached(reset_at)) {   /* /reset: between card writes */
            printf("restarting\n");
            usb_leave();
            watchdog_hw->scratch[0] = reset_to_setup ? WHY_SETUP : WHY_RESET;   /* said at the next start */
            watchdog_reboot(0, 0, 0);
            for (;;)
                tight_loop_contents();
        }
        /* the link checked each half second; lost for LINK_LOST_MS (the
           router restarted, say): the splash, joined again */
        core0_at = CORE0_AT_WIFI;
        uint32_t now = to_ms_since_boot(get_absolute_time());
        if (now - link_checked_ms >= 500u) {
            link_checked_ms = now;
            if (cyw43_tcpip_link_status(&cyw43_state, CYW43_ITF_STA) == CYW43_LINK_UP) {
                link_ok_ms = now;
            } else if (now - link_ok_ms >= LINK_LOST_MS) {
                printf("the WiFi link is lost\n");
                join_wifi(true, false);
                link_ok_ms = to_ms_since_boot(get_absolute_time());
                show_status("waiting");
            }
        }
        /* this port's connection still for STALL_MS with bytes not
           acknowledged, or its request not all come: given up (delivery
           35) - a reader gone without a word held the port for good */
        if (conn.pcb && now - conn.moved_ms >= STALL_MS &&
            (!conn.started || tcp_sndqueuelen(conn.pcb) > 0 ||
             (!conn.refused && conn.queued < conn.total))) {   /* or its body stuck (delivery 51) */
            core0_at = CORE0_AT_GIVE_UP;
            printf("port %d: nothing came or was acknowledged for %u s - given up after %llu bytes\n", PORT,
                   STALL_MS / 1000u, (unsigned long long)conn.acked);
            finish_conn(true);
        }
#if CARD
        /* a code of this port's that nobody typed: off the screen when it is
           good no more (delivery 98 - until then it stood there until the next
           thing was said) */
        if (ask_code[0] && now - ask_code_ms >= ASK_CODE_MS) {
            ask_code[0] = '\0';
            show_status("waiting");
        }
        /* /format/NNNN: the card erased and made FAT32 (delivery 39) */
        if (format_due && time_reached(format_at)) {
            core0_at = CORE0_AT_CARD;
            do_format();
        }
#if SCREEN
        /* /factory-reset/NNNN (delivery 77) */
        if (factory_due && time_reached(factory_at)) {
            core0_at = CORE0_AT_CARD;
            do_factory();
        }
        /* new firmware (delivery 85): once the answer has gone out */
        if (update_due && conn.pcb == NULL)
            do_update();
        if (update_trial())
            trial_step(now);
#endif
        /* the fill: a chunk each time round, the screen told each 2 s */
        if (card_filling()) {
            core0_at = CORE0_AT_CARD;
            if (card_fill_step() != 0) {
                show_status("fill ended - /log");
            } else if (now - fill_shown_ms >= 2000u) {
                fill_shown_ms = now;
                char line[SCREEN_LINE_LEN];
                card_fill_progress(line, sizeof line);
                post_status(line);
            }
        }
        /* the catalogue's scan after a mount (delivery 46): a few entries
           each time round, the screen told each 2 s; it waits while a
           list goes to a reader or a format is due */
        if (catalog_scanning() && !link_listing() && !format_due) {
            core0_at = CORE0_AT_CARD;
            int r = catalog_step();
            if (r != 0) {
                char line[SCREEN_LINE_LEN];
                snprintf(line, sizeof line, r > 0 ? "books: %d" : "books: %d - scan FAILED, /log", catalog_count());
                show_status(line);
            } else if (now - fill_shown_ms >= 2000u) {
                fill_shown_ms = now;
                char line[SCREEN_LINE_LEN];
                snprintf(line, sizeof line, "listing books... %lu", (unsigned long)catalog_looked());
                post_status(line);
            }
        }
        /* the slot looked at - never while the card is in use */
        if (now - card_watched_ms >= (card_mounted() ? CARD_WATCH_MS : CARD_WAIT_MS) && !card_stream_busy() && !reading.active &&
            !(conn.pcb && conn.stream_mine)) {
            card_watched_ms = now;
            core0_at = CORE0_AT_CARD;
            if (card_watch()) {
                card_changed();
#if HOME
                /* A CARD PUT IN HAS THE SCREEN (delivery 124), its facts first */
                home_fill();
                home_filled_ms = to_ms_since_boot(get_absolute_time());
                if (card_put_in() && card_offer() == 0)
                    home_card_in();
#endif
            }
            /* the card still in, but a read of its catalogue failed: opened
               again (delivery 59) - not under a list on its way */
            if (catalog_failed() && card_mounted() && !link_listing())
                catalog_again();
            /* the panel's files with no date given one, once the time is
               known and the catalogue's scan is over (delivery 57) */
            if (dates_due && card_mounted() && !catalog_scanning() && card_date_files() >= 0)
                dates_due = false;
        }
        core0_at = CORE0_AT_READ;
        read_step();
        core0_at = CORE0_AT_LINK;
        link_poll();
#endif
        /* /N/card: what core 1 has read since is given to lwIP. And any
           answer with body left and NOTHING in flight (delivery 51): lwIP
           short of memory at a tcp_write left it waiting for an
           acknowledgement that could not come - asked again here. With
           bytes in flight on_sent goes on, as before. */
        core0_at = CORE0_AT_PUMP;
        if (conn.pcb && conn.started && !conn.refused && conn.queued < conn.total && conn.source != SRC_UPDATE &&
            (conn.stream_mine || tcp_sndqueuelen(conn.pcb) == 0))
            pump();
    }
}
