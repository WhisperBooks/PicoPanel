/* speedtest - the WiFi timing in C (notes/spike.md). NOT product code.

   The same test as spike/speedtest.py: joins the WiFi, listens on port
   8000, and answers GET /N with N MB of bytes from memory (not the card),
   so the WiFi alone is timed. The time is from the answer's first byte
   given to lwIP to its last byte acknowledged by the reader, and printed
   on USB serial with the signal's strength. One connection at a time.
   No screen is started: on the Presto this is "off".

   On Windows, in PowerShell (curl.exe, not curl):
     curl.exe -o NUL -w "%{speed_download} B/s`n" http://IP:8000/64 */

#include <stdio.h>
#include <string.h>

#include "pico/stdlib.h"
#include "pico/stdio_usb.h"
#include "pico/cyw43_arch.h"
#include "lwip/tcp.h"
#include "lwip/netif.h"
#include "lwip/ip4_addr.h"

#include "version.h"

/* The port listened on. */
#define PORT 8000
/* The bytes sent repeat every CHUNK bytes. */
#define CHUNK (64 * 1024)
/* The most that may be asked for, in MB. */
#define MAX_MB 2048
/* What is sent when the address names no number, in MB. */
#define DEFAULT_MB 64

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
    /* MB asked for. */
    uint32_t mb;
    /* Bytes of the header. */
    uint32_t header_len;
    /* Bytes of the body. */
    uint64_t total;
    /* Body bytes given to tcp_write. */
    uint64_t queued;
    /* Bytes (header and body) the reader has acknowledged. */
    uint64_t acked;
    /* When the header was given to lwIP. */
    absolute_time_t t0;
} conn_t;

/* The connection: one at a time; a second is refused. */
static conn_t conn;

/* The signal's strength now, in dBm (0 when not known). */
static int32_t rssi_now(void) {
    int32_t rssi = 0;
    if (cyw43_wifi_get_rssi(&cyw43_state, &rssi) != 0)
        rssi = 0;
    return rssi;
}

/* Ends the connection: lwIP's callbacks taken off, closed (or aborted
   when closing fails). Returns ERR_ABRT when it aborted - a callback of
   lwIP's must then return that. */
static err_t end_conn(void) {
    err_t result = ERR_OK;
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

/* Gives lwIP as much of the body as its send buffer takes. Returns
   ERR_ABRT when the connection was aborted. */
static err_t pump(void) {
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

/* The request is in: the header goes out, then the body. */
static err_t start_answer(void) {
    unsigned mb = DEFAULT_MB;
    if (sscanf(conn.req, "GET /%u", &mb) != 1)
        mb = DEFAULT_MB;
    if (mb < 1)
        mb = 1;
    if (mb > MAX_MB)
        mb = MAX_MB;
    conn.mb = mb;
    conn.total = (uint64_t)mb * 1024 * 1024;
    conn.queued = 0;
    conn.acked = 0;

    char header[160];
    int len = snprintf(header, sizeof header,
                       "HTTP/1.0 200 OK\r\nContent-Type: application/octet-stream\r\n"
                       "Content-Length: %llu\r\n\r\n",
                       (unsigned long long)conn.total);
    conn.header_len = (uint32_t)len;
    conn.started = true;
    conn.t0 = get_absolute_time();
    if (tcp_write(conn.pcb, header, (u16_t)len, TCP_WRITE_FLAG_COPY) != ERR_OK) {
        printf("the header could not be sent\n");
        return end_conn();
    }
    return pump();
}

/* lwIP: bytes acknowledged - more is given, or the timing is done. */
static err_t on_sent(void *arg, struct tcp_pcb *pcb, u16_t len) {
    (void)arg;
    (void)pcb;
    conn.acked += len;
    if (conn.acked >= (uint64_t)conn.header_len + conn.total) {
        int64_t us = absolute_time_diff_us(conn.t0, get_absolute_time());
        double secs = (double)us / 1e6;
        double rate = secs > 0 ? (double)conn.total / secs / 1e6 : 0;
        printf("%lu MB in %.2f s = %.2f MB/s (%.1f Mbit/s), rssi %ld dBm\n",
               (unsigned long)conn.mb, secs, rate, rate * 8, (long)rssi_now());
        return end_conn();
    }
    return pump();
}

/* lwIP: bytes came in - the request is gathered until its empty line. */
static err_t on_recv(void *arg, struct tcp_pcb *pcb, struct pbuf *p, err_t err) {
    (void)arg;
    if (p == NULL) {
        if (conn.started && conn.acked < (uint64_t)conn.header_len + conn.total)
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
    printf("dropped (lwIP error %d) after %llu bytes\n", err,
           (unsigned long long)conn.acked);
    conn.pcb = NULL;
}

/* lwIP: a reader connects - taken when no other is being answered. */
static err_t on_accept(void *arg, struct tcp_pcb *pcb, err_t err) {
    (void)arg;
    if (err != ERR_OK || pcb == NULL)
        return ERR_VAL;
    if (conn.pcb != NULL) {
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

int main(void) {
    stdio_init_all();
    for (uint32_t i = 0; i < CHUNK; i++)
        pattern[i] = (uint8_t)(i & 0xFF);

    /* Up to 5 s for a terminal on USB serial, so the first lines are seen. */
    for (int i = 0; i < 50 && !stdio_usb_connected(); i++)
        sleep_ms(100);
    printf("\nspeedtest (PicoPanel %d.%d.%d) on %s\n", PICOPANEL_MAJOR,
           PICOPANEL_MINOR, PICOPANEL_BUILD, BOARD_NAME);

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
        return 1;
    }
    /* Power saving off: it costs the speed being measured. */
    cyw43_wifi_pm(&cyw43_state, CYW43_NONE_PM);

    struct netif *nif = &cyw43_state.netif[CYW43_ITF_STA];
    const char *ip = ip4addr_ntoa(netif_ip4_addr(nif));
    printf("joined: %s, rssi %ld dBm\n", ip, (long)rssi_now());
    printf("in PowerShell:  curl.exe -o NUL -w \"%%{speed_download} B/s`n\" "
           "http://%s:%d/64\n", ip, PORT);

    struct tcp_pcb *listener = tcp_new_ip_type(IPADDR_TYPE_ANY);
    if (listener == NULL || tcp_bind(listener, IP_ANY_TYPE, PORT) != ERR_OK) {
        printf("port %d could not be taken\n", PORT);
        return 1;
    }
    listener = tcp_listen_with_backlog(listener, 1);
    tcp_accept(listener, on_accept);

    /* lwIP and the WiFi driver run here, as fast as the loop goes. */
    while (true)
        cyw43_arch_poll();
}
