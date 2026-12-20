/* setup.c - the WiFi joined, and set from a phone (setup.h). NOT product
   code. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"
#include "pico/rand.h"
#include "pico/unique_id.h"
#include "lwip/dhcp.h"
#include "lwip/netif.h"

#include "qrcodegen.h"

#include "setup.h"
#include "portal.h"
#include "screen.h"
#include "store.h"
#include "aim.h"
#include "touch.h"
#include "wifiui.h"

/* How long one try to join may take, in ms. */
#define JOIN_TRY_MS 20000u
/* The same for a network chosen on the page: a phone is waiting. */
#define JOIN_PAGE_MS 25000u
/* A network not seen this many times in one try is not there. */
#define JOIN_NOT_SEEN 3
/* The pause between rounds of tries, in ms. */
#define JOIN_PAUSE_MS 3000u
/* After the link was lost, the known networks alone are tried this long
   before the hotspot comes, in ms: a router restarting. */
#define LOST_PATIENCE_MS 120000u
/* A sweep over the channels may take this long, in ms. */
#define SCAN_MS 10000u
/* Sweeps in one look around, and the fewest. ONE SWEEP IS NOT ENOUGH
   (delivery 71): it takes the chip half a second, and on the owner's two
   panels, 2026-12-19, saw 0 - 3 networks; a panel that missed its own put up
   the hotspot at an ordinary start. */
#define SWEEPS 6
#define SWEEPS_LEAST 2
/* Sweeps with the hotspot up: a phone on it, or about to be, hears nothing of
   it while the radio is on other channels. */
#define SWEEPS_HOTSPOT 4
/* Rounds of tries before the hotspot comes when a network known was seen but
   not joined, or nothing at all was seen. */
#define ROUNDS 2
/* With no phone on the hotspot the known networks are looked for this often,
   in ms. */
#define LOOK_AGAIN_MS 30000u
/* After /setup they are left alone this long, in ms: the setup is wanted. */
#define ASKED_PATIENCE_MS 600000u
/* Who is on the hotspot is asked this often, in ms. */
#define PHONES_MS 1000u
/* A phone is gone when it has not been seen for this long, in ms. */
#define PHONE_GONE_MS 6000u
/* Once joined, the hotspot goes on this long at most, in ms, for the page to
   hear of it. NOT COUNTED ON since delivery 72: neither the Pixel's page nor
   the iPad's ever asked again once the panel was joining (the panel waited 15
   s, then 7, to the last) - the panel's own screen says it joined ... */
#define TELL_MS 2500u
/* ... and this long after it has. */
#define TOLD_MS 1000u
/* The page is given this long to have its answer before the factory reset
   begins, in ms. */
#define RESET_TOLD_MS 300u
/* The hotspot's channels: those allowed everywhere. */
#define CHANNEL_MAX 11
/* Devices on the hotspot asked about at most. */
#define PHONES_MAX 8
/* Characters of the hotspot's password. */
#define PASS_CHARS 10
/* The largest QR code made: version 4, 33 x 33 (SCREEN_QR_MAX). */
#define QR_VERSION 4

/* What is on the screen in the setup. */
typedef enum {
    /* Nothing of the setup's yet. */
    SHOWN_NONE = 0,
    /* The code that joins the hotspot. */
    SHOWN_JOIN,
    /* The page's code. */
    SHOWN_PAGE,
    /* How an Android phone gets to the page. */
    SHOWN_ANDROID,
    /* The page's code, and why the last try failed. */
    SHOWN_FAILED,
    /* The splash, with what goes on. */
    SHOWN_BUSY
} shown_t;

/* How long step waits for something to come, in ms: shorter while the screen is
   touched - a finger is quick. */
static uint32_t step_ms = 20;
/* The touch chip answers: the codes' screen says so. */
static bool touchable;
/* What the scans see. */
static portal_nets_t nets;
/* The last look around was a whole one (SWEEPS). */
static bool seen_all;
/* The channel of the strongest of them, 0 when none was seen. */
static int best_channel;
/* Its signal. */
static int best_rssi;
/* The setup's codes are on the screen. */
static bool codes_shown;
/* The nick the page gave, until it is taken. */
static char nick[PORTAL_NICK_LEN];
/* The nick given out by setup_take_nick. */
static char nick_taken[PORTAL_NICK_LEN];
/* The hotspot's name. */
static char hot_name[STORE_SSID_LEN];
/* Its password. */
static char hot_pass[PASS_CHARS + 1];
/* This board's tag: the end of its chip's own number - not of the card's id,
   which two panels with copies of one card share. */
static char tag[PORTAL_TAG_LEN];
/* The known network the panel is on, or was when the link was lost ("" :
   none, or the hotspot's doing): joined again as it was, its address and the
   readers' connections kept if the router gives the same. */
static char on_ssid[STORE_SSID_LEN];

/* ms since power-on (portal.h). */
uint32_t portal_now_ms(void) {
    return to_ms_since_boot(get_absolute_time());
}

/* The setup's codes are on the screen (setup.h). */
bool setup_shown(void) {
    return codes_shown;
}

/* The nick (setup.h). */
const char *setup_take_nick(void) {
    memcpy(nick_taken, nick, sizeof nick_taken);
    nick[0] = '\0';
    return nick_taken;
}

/* Runs the WiFi's driver and lwIP for a moment. */
static void step(void) {
    setup_tick();
    cyw43_arch_poll();
    portal_poll();
    cyw43_arch_wait_for_work_until(make_timeout_time_ms(step_ms));
}

/* The same for ms milliseconds. */
static void step_for(uint32_t ms) {
    uint32_t from = portal_now_ms();
    while (portal_now_ms() - from < ms)
        step();
}

/* ---- scanning ------------------------------------------------------------- */

/* The driver: a network seen - kept in its place, the strongest first; the
   same name seen again (several access points) is one network. Other panels'
   hotspots are left out, and hidden names. */
static int on_seen(void *env, const cyw43_ev_scan_result_t *r) {
    (void)env;
    portal_net_t net;
    memset(&net, 0, sizeof net);
    size_t len = r->ssid_len < STORE_SSID_LEN ? r->ssid_len : STORE_SSID_LEN - 1;
    memcpy(net.ssid, r->ssid, len);
    if (!net.ssid[0] || strncmp(net.ssid, PORTAL_SSID_HEAD, strlen(PORTAL_SSID_HEAD)) == 0)
        return 0;
    net.rssi = (int8_t)(r->rssi < -127 ? -127 : r->rssi > 0 ? 0 : r->rssi);
    net.locked = r->auth_mode != 0;
    if (net.rssi > best_rssi && (r->channel & 0xff) >= 1 && (r->channel & 0xff) <= CHANNEL_MAX) {
        best_rssi = net.rssi;
        best_channel = r->channel & 0xff;
    }
    for (int i = 0; i < nets.n; i++) {
        if (strcmp(nets.net[i].ssid, net.ssid) != 0)
            continue;
        if (nets.net[i].rssi >= net.rssi)
            return 0;
        nets.n--;                        /* this one is stronger: put in again below */
        memmove(&nets.net[i], &nets.net[i + 1], (size_t)(nets.n - i) * sizeof net);
        break;
    }
    int at = nets.n;
    while (at > 0 && nets.net[at - 1].rssi < net.rssi)
        at--;
    if (at >= PORTAL_NETS)
        return 0;
    if (nets.n == PORTAL_NETS)
        nets.n--;                        /* the weakest makes room */
    memmove(&nets.net[at + 1], &nets.net[at], (size_t)(nets.n - at) * sizeof net);
    nets.net[at] = net;
    nets.n++;
    return 0;
}

/* Whether the last scan saw a network: its signal, or -128. */
static int signal_of(const char *ssid);

/* One of the networks known was seen. */
static bool known_seen(void) {
    for (int i = 0; i < store_count(); i++)
        if (signal_of(store_net(i)->ssid) != -128)
            return true;
    return signal_of(WIFI_SSID) != -128;
}

/* Looks what networks there are, into nets: what so many sweeps see together
   - with until_known only until a network known was seen. Every other sweep
   listens only: an access point answers a call or is heard by its own. */
static void scan(int sweeps, bool until_known) {
    nets.n = 0;
    best_channel = 0;
    best_rssi = -128;
    int rc = 0, sweep = 0;
    uint32_t began = portal_now_ms();
    while (sweep < sweeps && rc == 0 && !(until_known && sweep >= SWEEPS_LEAST && known_seen())) {
        cyw43_wifi_scan_options_t opts;
        memset(&opts, 0, sizeof opts);
        opts.scan_type = (int8_t)(sweep % 2);
        rc = cyw43_wifi_scan(&cyw43_state, &opts, NULL, on_seen);
        uint32_t from = portal_now_ms();
        while (rc == 0 && cyw43_wifi_scan_active(&cyw43_state) && portal_now_ms() - from < SCAN_MS)
            step();
        sweep++;
    }
    seen_all = sweep == SWEEPS;
    printf("scan: %d networks seen in %d sweeps, %.1f s%s\n", nets.n, sweep,
           (double)(portal_now_ms() - began) / 1000.0, rc ? " - the WiFi chip refused" : "");
}

/* As said above. */
static int signal_of(const char *ssid) {
    for (int i = 0; i < nets.n; i++)
        if (strcmp(nets.net[i].ssid, ssid) == 0)
            return nets.net[i].rssi;
    return -128;
}

/* ---- joining -------------------------------------------------------------- */

/* Leaves whatever network the panel is on or trying, and gives up the
   address it had there: it would be taken for the next one's. */
static void leave(void) {
    struct netif *nif = &cyw43_state.netif[CYW43_ITF_STA];
    on_ssid[0] = '\0';
    cyw43_wifi_leave(&cyw43_state, CYW43_ITF_STA);
    step_for(300);                       /* the chip's word of it comes later, and would end a new try */
    cyw43_arch_lwip_begin();
    dhcp_release_and_stop(nif);
    netif_set_addr(nif, IP4_ADDR_ANY4, IP4_ADDR_ANY4, IP4_ADDR_ANY4);
    dhcp_start(nif);
    cyw43_arch_lwip_end();
}

/* One try to join a network: true when it is joined with an address; else
   why put in *why. Watches the link itself rather than the SDK's
   cyw43_arch_wifi_connect_timeout_ms, whose timeout says the same for a
   network not seen and a router giving no address. */
static bool join_try(const char *ssid, const char *pass, uint32_t ms, const char **why) {
    uint32_t auth = pass[0] ? CYW43_AUTH_WPA2_AES_PSK : CYW43_AUTH_OPEN;
    const char *key = pass[0] ? pass : NULL;
    if (cyw43_arch_wifi_connect_async(ssid, key, auth) != 0) {
        *why = "WiFi chip refused";
        return false;
    }
    int not_seen = 0;                    /* times the network was missing */
    bool no_address = false;             /* joined, waiting for the router's address */
    uint32_t from = portal_now_ms();
    while (portal_now_ms() - from < ms) {
        int st = cyw43_tcpip_link_status(&cyw43_state, CYW43_ITF_STA);
        if (st == CYW43_LINK_UP)
            return true;
        if (st == CYW43_LINK_BADAUTH) {
            *why = "Password refused";
            return false;
        }
        if (st == CYW43_LINK_FAIL) {
            *why = "Connection failed";
            return false;
        }
        if (st == CYW43_LINK_NONET) {    /* not seen: asked again, as the SDK does */
            if (++not_seen >= JOIN_NOT_SEEN)
                break;
            cyw43_arch_wifi_connect_async(ssid, key, auth);
        }
        if (st == CYW43_LINK_NOIP)
            no_address = true;
        step();
    }
    *why = no_address ? "Router gave no address" : not_seen ? "Network not found" : "No answer from WiFi";
    return false;
}

/* Tries one network, whatever was tried before it. n: its number, for the
   log - its name is not said. */
static bool join_one(const char *ssid, const char *pass, int n, const char **why) {
    if (strcmp(on_ssid, ssid) != 0)
        leave();
    bool ok = join_try(ssid, pass, JOIN_TRY_MS, why);
    if (ok)
        snprintf(on_ssid, sizeof on_ssid, "%s", ssid);
    if (ok)
        printf("joined with network %d of those known\n", n);
    else
        printf("not joined with network %d of those known: %s\n", n, *why);
    return ok;
}

/* Tries the networks known, as setup.h says, after a scan. seen_only: only
   those the scan saw (a phone may be about to join the hotspot: no time is
   given to the others). The built-in one is the last, number 0. */
static bool __attribute__((noinline)) join_known(bool seen_only, const char **why) {
    scan(seen_only ? SWEEPS_HOTSPOT : SWEEPS, true);
    uint32_t tried = 0;                  /* bit i: network i */
    int count = store_count();
    for (;;) {
        int best = -1, best_signal = -128;
        for (int i = 0; i < count; i++) {
            int s = signal_of(store_net(i)->ssid);
            if (!(tried & (1u << i)) && s > best_signal) {
                best = i;
                best_signal = s;
            }
        }
        if (best < 0)
            break;
        tried |= 1u << best;
        if (join_one(store_net(best)->ssid, store_net(best)->pass, best + 1, why))
            return true;
    }
    for (int i = 0; i < count && !seen_only; i++)
        if (!(tried & (1u << i)) && store_net(i)->typed &&
            join_one(store_net(i)->ssid, store_net(i)->pass, i + 1, why))
            return true;
    if (seen_only && signal_of(WIFI_SSID) == -128)
        return false;
    return join_one(WIFI_SSID, WIFI_PASSWORD, 0, why);
}

/* ---- the hotspot and its screens ------------------------------------------ */

/* Core 0's stack is 4 KB, and lwIP's callbacks run on top of hotspot():
   what has a buffer is kept out of its frame (noinline). */

/* Writes what the board keeps to flash, the screen dark meanwhile (store.h).
   What is shown next lights it again. */
static void __attribute__((noinline)) save(bool wipe) {
    screen_show(SCREEN_OFF, NULL, 0);
    bool ok = store_save(wipe);
    printf(ok ? "store: written - %d networks kept\n" : "store: NOT WRITTEN - %d networks, until a restart\n",
           store_count());
}

/* Shows a QR code of text with two lines over it and two under it. */
static void __attribute__((noinline)) show_code(const char *text, const char *l0, const char *l1, const char *l2,
                                                const char *l3) {
    /* on the stack - some 700 bytes, from the main loop alone: the Pico 2 W
       has no SRAM to keep them in for good */
    uint8_t work[qrcodegen_BUFFER_LEN_FOR_VERSION(QR_VERSION)];
    uint8_t code[qrcodegen_BUFFER_LEN_FOR_VERSION(QR_VERSION)];
    uint64_t rows[4 * QR_VERSION + 17];
    char lines[4][SCREEN_LINE_LEN];
    snprintf(lines[0], SCREEN_LINE_LEN, "%s", l0);
    snprintf(lines[1], SCREEN_LINE_LEN, "%s", l1);
    snprintf(lines[2], SCREEN_LINE_LEN, "%s", l2);
    snprintf(lines[3], SCREEN_LINE_LEN, "%s", l3);
    int size = 0;
    if (qrcodegen_encodeText(text, work, code, qrcodegen_Ecc_LOW, 1, QR_VERSION, qrcodegen_Mask_AUTO, true))
        size = qrcodegen_getSize(code);
    for (int y = 0; y < size; y++) {
        rows[y] = 0;
        for (int x = 0; x < size; x++)
            if (qrcodegen_getModule(code, x, y))
                rows[y] |= (uint64_t)1 << x;
    }
    memset(work, 0, sizeof work);        /* the hotspot's password was in it */
    codes_shown = true;
    screen_qr(lines, rows, size);
}

/* Shows the code that joins the hotspot. */
static void __attribute__((noinline)) show_join(void) {
    char text[80], l2[SCREEN_LINE_LEN], l3[SCREEN_LINE_LEN];
    snprintf(text, sizeof text, "WIFI:T:WPA;S:%s;P:%s;;", hot_name, hot_pass);
    snprintf(l2, sizeof l2, "or join %.23s", hot_name);
    snprintf(l3, sizeof l3, "password %s", hot_pass);
    if (touchable)
        show_code(text, "Step 1: scan with a phone", "or touch here to type it in", l2, l3);
    else
        show_code(text, "Step 1 of 2: scan this with", "a phone or tablet to join it", l2, l3);
}

/* Shows the page's code - A STEP OF ITS OWN since delivery 72: an iPad or
   iPhone that joined by its camera opens no page by itself (the owner
   2026-12-19 13:25: "I had to open settings to actually get the setup page"),
   and "if no page opens, scan this too" was passed over. why: what the last try came to (NULL: none yet). */
static void __attribute__((noinline)) show_page(const char *why) {
    char text[40];
    snprintf(text, sizeof text, "http://" PORTAL_ADDRESS "/%s", tag);
    show_code(text, why ? why : "Step 2 of 2: scan this too",
              why ? "- try again on the phone" : "to open the setup page", "or, mobile data off, open:", PORTAL_ADDRESS);
}

/* The same step on an Android phone, IN WORDS, NO CODE (delivery 78): the
   hotspot has no internet, so Android keeps mobile data for all but its own
   sign-in page - a browser opened by the code never reached the panel (the
   owner's Pixel, 2026-12-19 16:26: on the hotspot for four minutes, the page
   not asked for once). why: as show_page. */
static void __attribute__((noinline)) show_android(const char *why) {
    static char lines[SCREEN_LINES][SCREEN_LINE_LEN];   /* not for core 0's 4 KB of stack */
    memset(lines, 0, sizeof lines);
    snprintf(lines[0], SCREEN_LINE_LEN, "%s", why ? why : "Step 2 of 2: on the phone");
    snprintf(lines[1], SCREEN_LINE_LEN, why ? "- try again on the phone" : "pull down from the top, tap");
    if (!why)
        snprintf(lines[2], SCREEN_LINE_LEN, "\"Sign in to network\"");
    snprintf(lines[4], SCREEN_LINE_LEN, why ? "Page gone? Turn mobile data" : "Not there? Turn mobile data");
    snprintf(lines[5], SCREEN_LINE_LEN, "off, and open in a browser:");
    snprintf(lines[7], SCREEN_LINE_LEN, "http://" PORTAL_ADDRESS);
    screen_show(SCREEN_STILL, lines, SCREEN_LINES);
}

/* Shows a line under the splash, the codes gone. */
static void show_busy(const char *text) {
    codes_shown = false;
    setup_status(text);
}

/* Makes the hotspot's name and a new password. No characters that look alike:
   it may have to be typed. */
static void __attribute__((noinline)) make_names(void) {
    static const char from[] = "abcdefghjkmnpqrstuvwxyz23456789";
    pico_unique_board_id_t id;
    pico_get_unique_board_id(&id);
    snprintf(tag, sizeof tag, "%02X%02X", id.id[PICO_UNIQUE_BOARD_ID_SIZE_BYTES - 2],
             id.id[PICO_UNIQUE_BOARD_ID_SIZE_BYTES - 1]);
    snprintf(hot_name, sizeof hot_name, PORTAL_SSID_HEAD "%s", tag);
    for (int i = 0; i < PASS_CHARS; i++)
        hot_pass[i] = from[get_rand_32() % (sizeof from - 1)];
    hot_pass[PASS_CHARS] = '\0';
}

/* Devices on the hotspot now. */
static int phones_now(void) {
    uint8_t macs[PHONES_MAX * 6];
    int n = PHONES_MAX;
    cyw43_wifi_ap_get_stas(&cyw43_state, &n, macs);
    return n;
}

/* The network chosen on the page: tried; kept when it works, else why put in
   *why. */
static bool __attribute__((noinline)) join_chosen(const portal_join_t *j, const char **why) {
    show_busy("Connecting to WiFi");
    bool ok = false;
    for (int i = 0; i < 2 && !ok; i++) {
        leave();
        ok = join_try(j->ssid, j->pass, JOIN_PAGE_MS, why);
        if (!ok && strcmp(*why, "Password refused") != 0)
            break;                       /* refused: once more - the chip is now and then wrong about it */
    }
    if (!ok) {
        printf("setup: not joined: %s\n", *why);
        cyw43_wifi_leave(&cyw43_state, CYW43_ITF_STA);
        portal_say(PORTAL_FAILED, *why);
        return false;
    }
    snprintf(on_ssid, sizeof on_ssid, "%s", j->ssid);
    portal_say(PORTAL_JOINED, ip4addr_ntoa(netif_ip4_addr(&cyw43_state.netif[CYW43_ITF_STA])));
    store_add(j->ssid, j->pass, j->typed);
    if (j->zone[0])
        store_set_zone(j->zone);
    save(false);
    if (j->zone[0])
        setup_zone_changed();
    memcpy(nick, j->nick, sizeof nick);
    printf("setup: joined, and kept\n");
    show_busy("Joined your WiFi");
    return true;
}

/* The network chosen and typed on the panel itself (wifiui.h), the hotspot going
   on: true when it is joined. Ends too when the page wants something done. */
static bool __attribute__((noinline)) own_screen(const char **why) {
    static portal_join_t own;            /* core 0's stack is 4 KB */
    bool joined = false;
    step_ms = 4;
    if (touch_blind()) {                 /* the ResTouch's foils, the first time */
        aim_t aimed = AIM_GOING;
        aim_start();
        while (aimed == AIM_GOING && !portal_asked()) {
            step();
            aimed = aim_step();
        }
        if (aimed == AIM_GOING)
            aim_stop();
        if (aimed != AIM_DONE) {
            step_ms = 20;
            return false;
        }
    }
    printf("setup: on the panel's own screen\n");
    wifiui_open(&nets);
    wifiui_t want = WIFIUI_GOING;
    while (!joined && want != WIFIUI_CLOSED && !portal_asked()) {
        step();
        if (portal_wants_scan()) {       /* the page's: both have what is seen */
            scan(SWEEPS_HOTSPOT, false);
            portal_scanned();
            wifiui_nets(&nets);
        }
        want = wifiui_step(&own);
        if (want == WIFIUI_SCAN) {
            scan(SWEEPS_HOTSPOT, false);
            wifiui_nets(&nets);
        } else if (want == WIFIUI_JOIN) {
            portal_say(PORTAL_JOINING, "");
            joined = join_chosen(&own, why);
            memset(&own, 0, sizeof own);
            if (!joined) {
                codes_shown = true;      /* the password again: no picture of it */
                wifiui_failed(*why);
            }
        }
    }
    wifiui_close();
    step_ms = 20;
    return joined;
}

/* The hotspot, its page and its codes, until a network is joined. asked: by
   /setup. False when it could not be made, or after ASKED_PATIENCE_MS with no
   phone on it: the known networks are then to be tried. */
static bool hotspot(bool asked, const char **why) {
    struct netif *sta = &cyw43_state.netif[CYW43_ITF_STA], *ap = &cyw43_state.netif[CYW43_ITF_AP];
    static portal_join_t join;
    make_names();
    if (asked || !seen_all)              /* asked: the last look may be hours old */
        scan(SWEEPS, false);             /* all there are, for the page */
    leave();
    /* on the channel of the network likely to be chosen: the radio has one
       channel for both, and takes the hotspot along when the panel joins
       another - the phone loses it, and the page never hears (delivery 71) */
    if (best_channel)
        cyw43_wifi_ap_set_channel(&cyw43_state, (uint32_t)best_channel);
    cyw43_arch_enable_ap_mode(hot_name, hot_pass, CYW43_AUTH_WPA2_AES_PSK);
    cyw43_wifi_pm(&cyw43_state, CYW43_NONE_PM);
    cyw43_arch_lwip_begin();
    bool up = portal_start(ap, tag, &nets);
    cyw43_arch_lwip_end();
    printf(up ? "setup: the hotspot %s is up, its page at http://%s/\n" : "setup: no memory for the hotspot (%s)%s\n",
           hot_name, up ? PORTAL_ADDRESS : "");
    printf("setup: the hotspot's channel %d\n", best_channel ? best_channel : 3);
    bool joined = false;
    shown_t shown = SHOWN_NONE;
    uint32_t began = portal_now_ms(), looked = began, counted = began, seen = began;
    bool here = false;                   /* a phone is on it */
    bool let_go = true;                  /* the screen is not touched since it was shown */
    touchable = touch_start();
    unsigned phones = 0;                 /* addresses given when none was */
    while (up && !joined) {
        step();
        uint32_t now = portal_now_ms();
        if (now - counted >= PHONES_MS) {
            counted = now;
            if (phones_now() > 0)
                seen = now;
            if (!here && portal_phones() != phones) {
                here = true;
                seen = now;
                printf("setup: a phone is on the hotspot\n");
            } else if (here && now - seen >= PHONE_GONE_MS) {
                here = false;
                portal_gone();
                printf("setup: the phone has gone\n");
                if (shown == SHOWN_FAILED)
                    shown = SHOWN_NONE;
            }
            if (!here)
                phones = portal_phones();
        }
        shown_t want = !here ? SHOWN_JOIN : shown == SHOWN_FAILED ? SHOWN_FAILED
                       : portal_android() ? SHOWN_ANDROID : SHOWN_PAGE;
        if (want != shown) {
            shown = want;
            if (want == SHOWN_JOIN)
                show_join();
            else if (want == SHOWN_ANDROID)
                show_android(NULL);
            else
                show_page(NULL);
        }
        if (touchable) {
            int x, y;
            touch_poll();
            bool down = touch_raw(&x, &y);
            if (down && let_go) {
                joined = own_screen(why);
                shown = SHOWN_NONE;
                looked = portal_now_ms();
                began = looked;          /* after /setup: the setup is still wanted */
            }
            let_go = !down && !joined;
            if (joined)
                break;
        }
        char gone[STORE_SSID_LEN];
        if (portal_take_forget(gone) && store_forget(gone)) {
            save(true);                  /* from both sectors: its password is not to stay */
            shown = SHOWN_NONE;
        }
        if (portal_wants_scan()) {
            scan(SWEEPS_HOTSPOT, false);
            portal_scanned();
        }
        if (portal_take_reset()) {
            step_for(RESET_TOLD_MS);     /* the page's answer goes */
            codes_shown = false;
            portal_say(PORTAL_STOPPED, setup_factory_reset());   /* back only when it stopped */
            shown = SHOWN_NONE;
        }
        if (portal_take_join(&join)) {
            joined = join_chosen(&join, why);
            memset(&join, 0, sizeof join);
            if (!joined) {
                here = true;
                seen = portal_now_ms();
                shown = SHOWN_FAILED;
                if (portal_android())
                    show_android(*why);
                else
                    show_page(*why);
            }
        }
        /* nobody here: the known networks looked for */
        now = portal_now_ms();
        if (!joined && !here && phones_now() == 0) {
            if (asked && now - began >= ASKED_PATIENCE_MS)
                break;
            if (!asked && now - looked >= LOOK_AGAIN_MS) {
                joined = join_known(true, why);
                if (joined)
                    show_busy("Joined your WiFi");
                else
                    leave();
                looked = portal_now_ms();
            }
        }
    }
    /* the page is told, then the hotspot ends */
    uint32_t from = portal_now_ms(), told = 0;
    while (joined && here && portal_now_ms() - from < TELL_MS) {
        step();
        if (portal_told() && told == 0)
            told = portal_now_ms() | 1u;
        if (told != 0 && portal_now_ms() - told >= TOLD_MS)
            break;
    }
    cyw43_arch_lwip_begin();
    portal_stop();
    cyw43_arch_lwip_end();
    cyw43_arch_disable_ap_mode();
    cyw43_arch_lwip_begin();
    netif_set_default(sta);
    cyw43_arch_lwip_end();
    memset(hot_pass, 0, sizeof hot_pass);
    codes_shown = false;
    printf("setup: the hotspot is off%s\n", joined && here ? told ? " - the page knows" : " - the page did not ask" : "");
    return joined;
}

/* Joins a network (setup.h). */
void setup_join(bool again, bool ask) {
    const char *why = NULL;
    uint32_t from = portal_now_ms();
    int rounds = ROUNDS;
    while (true) {
        if (!ask) {
            show_busy(why ? why : again ? "WiFi lost - reconnecting" : "Connecting to WiFi");
            if (join_known(false, &why))
                return;
            show_busy(why);
            step_for(JOIN_PAUSE_MS);
            if ((--rounds > 0 && (known_seen() || nets.n == 0)) ||
                (again && portal_now_ms() - from < LOST_PATIENCE_MS))
                continue;
        }
        if (hotspot(ask, &why))
            return;
        ask = false;
    }
}
