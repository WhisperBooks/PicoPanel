/* speedtest - the WiFi timing in C (notes/spike.md). NOT product code.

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

   On Windows, in PowerShell (curl.exe, not curl):
     curl.exe -o NUL -w "%{speed_download} B/s`n" http://IP:8000/64/draw */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pico/stdlib.h"
#include "pico/stdio_usb.h"
#include "pico/cyw43_arch.h"
#include "hardware/clocks.h"
#include "lwip/tcp.h"
#include "lwip/netif.h"
#include "lwip/ip4_addr.h"

#include "version.h"
#include "screen.h"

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
   speedtest. */
#define LWIP_IN_PSRAM (SCREEN_PRESTO && !PRESTO_LWIP_SRAM)

#if LWIP_IN_PSRAM
#include "hardware/psram.h"
#endif

/* 1 when the build reads the SD card (the Presto's, CMakeLists.txt). */
#ifndef CARD
#define CARD 0
#endif
#if CARD
#include "card.h"
#include "link.h"
#endif

/* The port listened on. */
#define PORT 8000
/* The bytes sent repeat every CHUNK bytes: 8 KB on the Presto (its SRAM
   was the picture's when lwIP was compared there, delivery 11 - kept
   so the figures still compare), 64 KB elsewhere. lwIP points at them, a segment
   (1460 bytes) at a time, so the size does not change the speed. */
#if SCREEN_PRESTO
#define CHUNK (8 * 1024)
#else
#define CHUNK (64 * 1024)
#endif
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
    SRC_STREAM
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
} conn_t;

/* The connection: one at a time; a second is refused. */
static conn_t conn;

/* The screen is running (the Presto's started at power-on). */
static bool screen_on;
/* The screen's mode now: kept from one timing to the next. */
static screen_mode_t screen_mode = SCREEN_OFF;
/* The board's address, as text, for the screen. */
static char ip_text[16];
#if SCREEN
/* The last timing, two lines for the screen (empty before the first). */
static char result_lines[2][SCREEN_LINE_LEN];
#endif

/* The signal's strength now, in dBm (0 when not known). */
static int32_t rssi_now(void) {
    int32_t rssi = 0;
    if (cyw43_wifi_get_rssi(&cyw43_state, &rssi) != 0)
        rssi = 0;
    return rssi;
}

#if SCREEN
/* The signal's strength as last read (show_status reads it; a
   download's progress uses this, not asking the radio each second). */
static long last_rssi;

/* The screen's lines: the board, its address, the signal (read again
   when fresh), the mode, what it is doing and the last result. Returns
   how many. */
static int build_status(char lines[][SCREEN_LINE_LEN], const char *doing, bool fresh) {
    int n = 0;
    if (fresh)
        last_rssi = (long)rssi_now();
    memset(lines, 0, SCREEN_LINES * SCREEN_LINE_LEN);
    snprintf(lines[n++], SCREEN_LINE_LEN, "speedtest  PicoPanel %d", PICOPANEL_BUILD);
    snprintf(lines[n++], SCREEN_LINE_LEN, "%.15s:%d", ip_text[0] ? ip_text : "-", PORT);
    snprintf(lines[n++], SCREEN_LINE_LEN, "rssi %ld dBm", last_rssi);
    snprintf(lines[n++], SCREEN_LINE_LEN, "screen %s", mode_names[screen_mode]);
    n++;                                 /* a blank line */
    snprintf(lines[n++], SCREEN_LINE_LEN, "%.30s", doing);
    memcpy(lines[n++], result_lines[0], SCREEN_LINE_LEN);
    memcpy(lines[n++], result_lines[1], SCREEN_LINE_LEN);
    return n;
}
#endif

/* Shows on the screen (when there is one) the board, its address, the
   signal, the mode, what it is doing and the last timing, and waits
   until core 1 has drawn it. */
static void show_status(const char *doing) {
#if SCREEN
    char lines[SCREEN_LINES][SCREEN_LINE_LEN];
    if (!screen_on)
        return;
    int n = build_status(lines, doing, true);
    if (!screen_show(screen_mode, (const char (*)[SCREEN_LINE_LEN])lines, n))
        printf("screen: core 1 did not answer\n");
#else
    (void)doing;
#endif
}

#if SCREEN && CARD
/* The same, without waiting and without asking the radio (a download's
   progress): dropped when core 1 has not drawn the one before. */
static void post_status(const char *doing) {
    char lines[SCREEN_LINES][SCREEN_LINE_LEN];
    if (!screen_on)
        return;
    int n = build_status(lines, doing, false);
    screen_post(screen_mode, (const char (*)[SCREEN_LINE_LEN])lines, n);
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

/* Ends the connection: lwIP's callbacks taken off, closed (or aborted
   when closing fails). Returns ERR_ABRT when it aborted - a callback of
   lwIP's must then return that. */
static err_t end_conn(void) {
    err_t result = ERR_OK;
#if CARD
    if (conn.source == SRC_CARD)
        card_stream_stop();
#endif
    struct tcp_pcb *pcb = conn.pcb;
    conn.pcb = NULL;
    if (pcb) {
        tcp_arg(pcb, NULL);
        tcp_recv(pcb, NULL);
        tcp_sent(pcb, NULL);
        tcp_err(pcb, NULL);
        if (tcp_close(pcb) != ERR_OK) {
            tcp_abort(pcb);
            result = ERR_ABRT;
        }
    }
    return result;
}

#if CARD
/* SRC_CARD: gives lwIP as much of the card's file as its send buffer
   takes, from the buffers core 1 has read ahead (card.h's stream); when
   none is ready it returns, and the main loop calls again. Returns
   ERR_ABRT when the connection was aborted. */
static err_t pump_card(void) {
    while (conn.queued < conn.total) {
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
        err_t e = tcp_write(conn.pcb, conn.data, (u16_t)n, TCP_WRITE_FLAG_COPY);
        if (e == ERR_MEM)
            break;                       /* full for now: tcp_sent calls again */
        if (e != ERR_OK) {
            printf("tcp_write failed: %d\n", e);
            return end_conn();
        }
        conn.data += n;
        conn.avail -= (int)n;
        conn.queued += n;
        if (conn.avail == 0)
            card_stream_release();       /* copied into lwIP: core 1's again */
    }
    tcp_output(conn.pcb);
    return ERR_OK;
}
#endif

/* Gives lwIP as much of the body as its send buffer takes. Returns
   ERR_ABRT when the connection was aborted. */
static err_t pump(void) {
#if CARD
    if (conn.source == SRC_CARD)
        return pump_card();
#endif
    while (conn.queued < conn.total) {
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
   shown and sent as the answer's text. */
static void read_step(void) {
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
/* A pairing step's end (link.h): its line answered to the PC waiting,
   and shown on the screen. */
static void pair_done(bool ok, const char *text) {
#if SCREEN
    snprintf(result_lines[0], SCREEN_LINE_LEN, "%s", ok ? "pairing: ok" : "pairing: refused");
    snprintf(result_lines[1], SCREEN_LINE_LEN, "%.30s", text);
#endif
    if (conn.pcb)
        answer_text(ok ? "200 OK" : "409 Conflict", text);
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
        snprintf(doing, sizeof doing, "sending %.22s", name);
        char line[64];
        snprintf(line, sizeof line, "%llu / %llu MB %.2f MB/s", have >> 20, total >> 20, rate);
        snprintf(result_lines[0], SCREEN_LINE_LEN, "%.30s", line);
        result_lines[1][0] = '\0';
        post_status(doing);
        return;
    }
    snprintf(result_lines[0], SCREEN_LINE_LEN, "link book %.2f MB/s", rate);
    snprintf(result_lines[1], SCREEN_LINE_LEN, "%llu MB in %.0f s", total >> 20, secs);
    show_status("waiting");
#else
    (void)path;
    (void)have;
    (void)total;
    (void)secs;
    (void)done;
#endif
}

/* The PC's pairing addresses (/readers, /pair/N, /code/NNNNNN): true
   when the request was one of them (answered, or answered when the
   reader has). */
static bool pairing_request(err_t *result) {
    const char *r = conn.req;
    static char text[600];
    if (strncmp(r, "GET /readers ", 13) == 0) {
        link_readers_text(text, sizeof text);
        *result = answer_text("200 OK", text);
        return true;
    }
    if (strncmp(r, "GET /pair/", 10) == 0) {
        int n = atoi(r + 10);
        conn.started = true;
        if (!link_pair_ask(n, pair_done))
            *result = answer_text("409 Conflict", "no such reader now (see /readers), or a step is going");
        else
            *result = ERR_OK;            /* answered when the reader has */
        return true;
    }
    if (strncmp(r, "GET /code/", 10) == 0) {
        char code[16];
        size_t n = 0;
        for (const char *p = r + 10; *p >= '0' && *p <= '9' && n < sizeof code - 1; p++)
            code[n++] = *p;
        code[n] = '\0';
        conn.started = true;
        if (!link_pair_confirm(code, pair_done))
            *result = answer_text("409 Conflict", "ask a reader first (/pair/N), then type the code it shows");
        else
            *result = ERR_OK;
        return true;
    }
    return false;
}
#endif

/* The request is in: the screen set as asked, then the header goes out,
   then the body. */
static err_t start_answer(void) {
    uint32_t mb;
    int mode;
    source_t source;
#if CARD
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
    if ((source == SRC_READ || source == SRC_STREAM) && card_stream_busy())
        return refuse("the card is sending a book to a reader - try again after");
    if (source == SRC_READ && !(card_ready() && card_open()))
        return refuse("no card here, or no file on it to read");
    if (source == SRC_CARD && !card_ready())
        return refuse("no card here, or no file on it to read");
    if (source != SRC_MEMORY && card_stream_busy())
        return refuse("the card is sending a book to a reader - try again after");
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
    }
#endif
    conn.queued = 0;
    conn.acked = 0;

    char doing[SCREEN_LINE_LEN];
    snprintf(doing, sizeof doing, "sending %lu MB%s", (unsigned long)(conn.total >> 20),
             source == SRC_CARD ? " (card)" : "");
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
    if (tcp_write(conn.pcb, header, (u16_t)len, TCP_WRITE_FLAG_COPY) != ERR_OK) {
        printf("the header could not be sent\n");
        return end_conn();
    }
    return pump();
}

/* The timing is done: printed, and shown on the screen. */
static void report(void) {
    int64_t us = absolute_time_diff_us(conn.t0, get_absolute_time());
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
    snprintf(result_lines[0], SCREEN_LINE_LEN, "%lu MB%s %.2f MB/s %ld dBm",
             (unsigned long)(conn.total >> 20), conn.source == SRC_CARD ? " card" : "", rate, rssi);
    if (screen_mode == SCREEN_DRAW || screen_mode == SCREEN_HALF)
        snprintf(result_lines[1], SCREEN_LINE_LEN, "%s: %.1f drawn %.1f fed",
                 mode_names[screen_mode], drawn, fed);
    else
        snprintf(result_lines[1], SCREEN_LINE_LEN, "%s: %.1f fed", mode_names[screen_mode], fed);
#endif
    printf("%lu MB%s in %.2f s = %.2f MB/s (%.1f Mbit/s), rssi %ld dBm, %s\n",
           (unsigned long)(conn.total >> 20), conn.source == SRC_CARD ? " from the card" : "",
           secs, rate, rate * 8, rssi, screen_text);
    show_status("waiting");
}

/* lwIP: bytes acknowledged - more is given, or the timing is done. */
static err_t on_sent(void *arg, struct tcp_pcb *pcb, u16_t len) {
    (void)arg;
    (void)pcb;
    conn.acked += len;
    if (conn.refused)
        return conn.acked >= conn.header_len ? end_conn() : ERR_OK;
    if (conn.acked >= (uint64_t)conn.header_len + conn.total) {
        err_t e = end_conn();            /* closed first: the reader is done */
        report();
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
    if (!conn.started) {
        size_t room = sizeof conn.req - 1 - conn.req_len;
        size_t take = p->tot_len < room ? p->tot_len : room;
        pbuf_copy_partial(p, conn.req + conn.req_len, (u16_t)take, 0);
        conn.req_len += take;
        conn.req[conn.req_len] = '\0';
    }
    tcp_recved(pcb, p->tot_len);
    pbuf_free(p);
    if (!conn.started &&
        (strstr(conn.req, "\r\n\r\n") || strstr(conn.req, "\n\n") ||
         conn.req_len == sizeof conn.req - 1))
        return start_answer();
    return ERR_OK;
}

/* lwIP: the connection is gone (reset, timed out); its pcb is freed. */
static void on_err(void *arg, err_t err) {
    (void)arg;
#if CARD
    if (conn.source == SRC_CARD)
        card_stream_stop();
#endif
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
#endif
    return conn.pcb != NULL;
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
    tcp_arg(pcb, NULL);
    tcp_recv(pcb, on_recv);
    tcp_sent(pcb, on_sent);
    tcp_err(pcb, on_err);
    return ERR_OK;
}

/* Starts the screen, joins the WiFi, listens, and runs lwIP. */
int main(void) {
    stdio_init_all();
    for (uint32_t i = 0; i < CHUNK; i++)
        pattern[i] = (uint8_t)(i & 0xFF);

    /* Up to 5 s for a terminal on USB serial, so the first lines are seen. */
    for (int i = 0; i < 50 && !stdio_usb_connected(); i++)
        sleep_ms(100);
    printf("\nspeedtest (PicoPanel %d.%d.%d) on %s, %lu MHz\n", PICOPANEL_MAJOR,
           PICOPANEL_MINOR, PICOPANEL_BUILD, BOARD_NAME,
           (unsigned long)(clock_get_hz(clk_sys) / 1000000u));

#if LWIP_IN_PSRAM
    /* lwIP's buffers are in PSRAM here (lwipopts.h): without it, stop. */
    if (!psram_is_available()) {
        printf("no PSRAM found - lwIP's buffers are there: stopped\n");
        return 1;
    }
#endif
#if SCREEN
    /* The screen first: on the Presto its PIO block is taken before the
       WiFi's driver picks one. */
    {
        char lines[2][SCREEN_LINE_LEN];
        snprintf(lines[0], SCREEN_LINE_LEN, "speedtest  PicoPanel %d", PICOPANEL_BUILD);
        snprintf(lines[1], SCREEN_LINE_LEN, "joining the WiFi");
        screen_on = screen_start((const char (*)[SCREEN_LINE_LEN])lines, 2);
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

    if (cyw43_arch_init_with_country(CYW43_COUNTRY_UK) != 0) {
        printf("the WiFi chip did not start\n");
        return 1;
    }
    cyw43_arch_enable_sta_mode();

    int joined = -1;
    for (int attempt = 1; attempt <= 5 && joined != 0; attempt++) {
        printf("joining %s (try %d)\n", WIFI_SSID, attempt);
        joined = cyw43_arch_wifi_connect_timeout_ms(WIFI_SSID, WIFI_PASSWORD,
                                                    CYW43_AUTH_WPA2_AES_PSK, 30000);
        if (joined != 0)
            printf("not joined: %d\n", joined);
    }
    if (joined != 0) {
        printf("giving up - check WIFI_SSID and WIFI_PASSWORD, 2.4 GHz only\n");
        show_status("WiFi not joined");
        return 1;
    }
    /* Power saving off: it costs the speed being measured. */
    cyw43_wifi_pm(&cyw43_state, CYW43_NONE_PM);

    struct netif *nif = &cyw43_state.netif[CYW43_ITF_STA];
    const char *ip = ip4addr_ntoa(netif_ip4_addr(nif));
    snprintf(ip_text, sizeof ip_text, "%s", ip);
    printf("joined: %s, rssi %ld dBm\n", ip_text, (long)rssi_now());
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
        printf("port %d could not be taken\n", PORT);
        return 1;
    }
    listener = tcp_listen_with_backlog(listener, 1);
    tcp_accept(listener, on_accept);
#if CARD
    {
        char version[24];
        snprintf(version, sizeof version, "PicoPanel %d.%d.%d", PICOPANEL_MAJOR, PICOPANEL_MINOR,
                 PICOPANEL_BUILD);
        if (link_start(version, book_done))
            printf("pairing from the PC: /readers, /pair/N, /code/NNNNNN on port %d\n", PORT);
    }
#endif
    show_status("waiting");

    /* lwIP and the WiFi driver run here, as fast as the loop goes; and a
       card read (/N/read), a chunk at a time. */
    while (true) {
        cyw43_arch_poll();
#if CARD
        read_step();
        link_poll();
        /* /N/card: what core 1 has read since is given to lwIP. */
        if (conn.pcb && conn.source == SRC_CARD && conn.started && !conn.refused &&
            conn.queued < conn.total)
            pump();
#endif
    }
}
