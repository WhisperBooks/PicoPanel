/* wifiui.c - the WiFi set on the panel itself (wifiui.h). NOT product code. */

#include <stdio.h>
#include <string.h>

#include "pico/stdlib.h"

#include "wifiui.h"
#include "keys.h"
#include "screen.h"
#include "store.h"
#include "touch.h"

/* Nothing touched for this long: back to the phone's code, in ms. */
#define QUIET_MS 180000u
/* Networks on one page of the list. */
#define PAGE 5
/* The fewest characters of a password, the most of a name and a password. */
#define PASS_MIN 8
/* As said. */
#define NAME_MOST (STORE_SSID_LEN - 1)
/* As said. */
#define PASS_MOST (STORE_PASS_LEN - 1)

/* Colours. */
#define C_BACK 0x101D38
/* A network's row, the field typed into. */
#define C_ROW 0x1D2C50
/* What is touched. */
#define C_TOUCHED 0x3B5290
/* A button. */
#define C_BUTTON 0x2B3D6B
/* The text. */
#define C_TEXT 0xF7EFDD
/* Text that matters less. */
#define C_DIM 0x9FB0D0
/* The titles, the cursor. */
#define C_TITLE 0xFFBE28
/* Why it did not work. */
#define C_BAD 0xFF8A8A

/* Which of its screens. */
typedef enum {
    /* The networks. */
    AT_LIST = 0,
    /* The same, while a look around is made. */
    AT_LOOKING,
    /* A hidden network's name. */
    AT_NAME,
    /* The password. */
    AT_PASS
} at_t;

/* What may be touched beside the keyboard: T_ROW + i is row i of the page. */
enum {
    /* Nothing. */
    T_NONE = 0,
    /* Back. */
    T_BACK,
    /* Look again. */
    T_AGAIN,
    /* Type a name. */
    T_OTHER,
    /* The next page. */
    T_MORE,
    /* The first row. */
    T_ROW
};

/* WHAT THE PICTURE SHOWS. Core 1 reads a copy of it (shown), changed only while
   screen_ready(). Both hold what is typed: wiped at the end. */
typedef struct {
    /* The screen. */
    at_t at;
    /* The networks. */
    portal_nets_t nets;
    /* The page of them. */
    int page;
    /* What is touched (T_). */
    int hit;
    /* The network chosen. */
    char ssid[STORE_SSID_LEN];
    /* Its name was typed. */
    bool typed;
    /* The password so far. */
    char pass[STORE_PASS_LEN];
    /* Why it did not work, or what is wanted ("" : nothing to say). */
    char words[48];
    /* How the keyboard looks. */
    keys_look_t keys;
} shown_t;

/* What it is at. */
static shown_t now;
/* What the picture shows. */
static shown_t shown;
/* All of it is to be drawn. */
static bool redraw;
/* The touch from before has ended: one that opened a screen does nothing on it. */
static bool armed;
/* It was touched at the last look. */
static bool was_down;
/* When something was last touched, in ms. */
static uint32_t touched_ms;

/* ---- the places --------------------------------------------------------------- */

/* A box. */
typedef struct {
    /* Its left top corner, its size. */
    int x, y, w, h;
} box_t;

/* Where a thing to be touched is, on the list or (Back alone) over the
   keyboard. */
static box_t place_of(int what, at_t at) {
    int w, h;
    screen_grab_size(&w, &h);
    bool big = w >= 480;
    int title = big ? 38 : 30, row = big ? 46 : 34, m = big ? 8 : 4, foot = title + PAGE * row;
    if (at == AT_NAME || at == AT_PASS)
        return what == T_BACK ? (box_t){m, big ? 6 : 4, big ? 76 : 44, big ? 34 : 26} : (box_t){0, 0, 0, 0};
    if (what >= T_ROW)
        return (box_t){m, title + (what - T_ROW) * row + 1, w - 2 * m, row - 3};
    if (what == T_MORE)
        return (box_t){w - m - (big ? 116 : 66), 3, big ? 116 : 66, title - 6};
    int third = (w - 2 * m) / 3, i = what - T_BACK;
    return (box_t){m + i * third + (i ? 2 : 0), foot + 2, third - (i ? 2 : 0), h - foot - 4};
}

/* Pages of the list. */
static int pages(const shown_t *s) {
    return s->nets.n > PAGE ? (s->nets.n + PAGE - 1) / PAGE : 1;
}

/* What of it can be touched now. */
static bool there(const shown_t *s, int what) {
    if (s->at == AT_NAME || s->at == AT_PASS)
        return what == T_BACK;
    if (s->at == AT_LOOKING)
        return false;
    if (what == T_MORE)
        return pages(s) > 1;
    return what < T_ROW || s->page * PAGE + what - T_ROW < s->nets.n;
}

/* What is at x, y (T_). */
static int thing_at(int x, int y) {
    for (int t = T_BACK; t < T_ROW + PAGE; t++) {
        box_t b = place_of(t, now.at);
        if (there(&now, t) && x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h)
            return t;
    }
    return T_NONE;
}

/* ---- the picture (core 1) --------------------------------------------------- */

/* A network's name as it can be shown: the font has the plain characters; "?"
   for each other one, and no name at all when little else is left of it. */
static void name_words(const char *ssid, char *out, size_t cap) {
    size_t n = 0;
    int plain = 0, others = 0;
    for (const char *p = ssid; *p && n + 1 < cap; p++) {
        unsigned char c = (unsigned char)*p;
        if (c >= ' ' && c < 127) {
            out[n++] = (char)c;
            plain += c != ' ';
        } else if ((c & 0xC0) != 0x80) {   /* the first byte of a character: its others are passed over */
            out[n++] = '?';
            others++;
        }
    }
    out[n] = '\0';
    if (plain < 2 || plain < others)
        snprintf(out, cap, "Name not shown here");
}

/* Text cut to w pixels, two stops at its end when it was. */
static void label_cut(const screen_canvas_t *to, int x, int y, int w, const screen_font_t *font, const char *text,
                      uint32_t rgb) {
    char t[STORE_SSID_LEN + 2];
    snprintf(t, sizeof t, "%s", text);
    for (size_t n = strlen(t); n > 2 && screen_label_width(font, t) > w; n--) {
        t[n - 1] = '\0';
        t[n - 2] = t[n - 3] = '.';
    }
    screen_label(to, x, y, font, t, rgb);
}

/* A button with its word. */
static void paint_button(const screen_canvas_t *to, int what, const char *word, bool big) {
    if (!there(&shown, what))
        return;
    box_t b = place_of(what, shown.at);
    screen_round(to, b.x, b.y, b.w, b.h, big ? 6 : 4, shown.hit == what ? C_TOUCHED : C_BUTTON);
    screen_label_mid(to, b.x + b.w / 2, b.y + b.h / 2, big ? FONT_16 : FONT_12, word, C_TEXT);
}

/* How strong a network is: four bars, the right end at x. */
static void paint_bars(const screen_canvas_t *to, int x, int y, int rssi, bool big) {
    int on = rssi >= -55 ? 4 : rssi >= -65 ? 3 : rssi >= -75 ? 2 : 1, u = big ? 2 : 1;
    for (int i = 0; i < 4; i++) {
        int h = (4 + 3 * i) * u;
        screen_box(to, x - (4 - i) * 4 * u, y - h, 3 * u, h, i < on ? C_TEXT : C_TOUCHED);
    }
}

/* A lock, its left bottom corner at x, y. */
static void paint_lock(const screen_canvas_t *to, int x, int y, bool big, uint32_t back) {
    int u = big ? 2 : 1;
    screen_round(to, x + u, y - 11 * u, 6 * u, 8 * u, 3 * u, C_DIM);
    screen_round(to, x + 2 * u + u / 2, y - 9 * u - u / 2, 3 * u, 6 * u, u, back);
    screen_round(to, x, y - 7 * u, 8 * u, 7 * u, u, C_DIM);
}

/* A network is kept in the board's flash: its password too. */
static const store_net_t *kept(const char *ssid) {
    for (int i = 0; i < store_count(); i++)
        if (strcmp(store_net(i)->ssid, ssid) == 0)
            return store_net(i);
    return NULL;
}

/* The list. */
static void paint_list(const screen_canvas_t *to, int w, int h, bool big) {
    const screen_font_t *large = big ? FONT_24 : FONT_16, *small = big ? FONT_16 : FONT_12;
    int m = big ? 12 : 8;
    screen_label(to, m, big ? 28 : 21, large, "Choose your WiFi", C_TITLE);
    if (shown.at == AT_LOOKING) {
        screen_label_mid(to, w / 2, h / 2, large, "Looking for networks...", C_TEXT);
        return;
    }
    char word[40];
    snprintf(word, sizeof word, "More %d/%d", shown.page + 1, pages(&shown));
    paint_button(to, T_MORE, word, big);
    if (shown.nets.n == 0)
        screen_label_mid(to, w / 2, h / 2 - 10, small, "No networks seen. Look again, or type the name.", C_TEXT);
    for (int i = 0; i < PAGE; i++) {
        if (!there(&shown, T_ROW + i))
            break;
        const portal_net_t *net = &shown.nets.net[shown.page * PAGE + i];
        box_t b = place_of(T_ROW + i, AT_LIST);
        if (b.y + b.h <= to->y0 || b.y >= to->y1)
            continue;
        uint32_t back = shown.hit == T_ROW + i ? C_TOUCHED : C_ROW;
        int mid = b.y + b.h / 2, right = b.x + b.w - m, u = big ? 2 : 1;
        screen_round(to, b.x, b.y, b.w, b.h, big ? 6 : 4, back);
        paint_bars(to, right, mid + 7 * u, net->rssi, big);
        right -= 24 * u;
        if (net->locked)
            paint_lock(to, right - 8 * u, mid + 6 * u, big, back);
        right -= 14 * u;
        const char *note = kept(net->ssid) ? "saved" : net->locked ? "" : "open";
        if (note[0]) {
            right -= screen_label_width(small, note);
            screen_label(to, right, mid + small->cap / 2, small, note, C_DIM);
            right -= 6 * u;
        }
        char name[STORE_SSID_LEN];
        name_words(net->ssid, name, sizeof name);
        label_cut(to, b.x + m, mid + large->cap / 2, right - b.x - m, large, name, C_TEXT);
    }
    paint_button(to, T_BACK, "Back", big);
    paint_button(to, T_AGAIN, "Look again", big);
    paint_button(to, T_OTHER, "Type a name", big);
}

/* What is over the keyboard: which network, and the field. The password is
   SHOWN: who types it stands before the panel, and unseen it would not come out
   right on keys this small. */
static void paint_typing(const screen_canvas_t *to, int w, bool big) {
    const screen_font_t *large = big ? FONT_24 : FONT_16, *small = big ? FONT_16 : FONT_12;
    bool name = shown.at == AT_NAME;
    int m = big ? 16 : 8, x = big ? 96 : 54;
    paint_button(to, T_BACK, "Back", big);
    char words[STORE_SSID_LEN];
    name_words(shown.ssid, words, sizeof words);
    screen_label(to, x, big ? 16 : 12, small, name ? "A hidden network" : "The password for", C_DIM);
    label_cut(to, x, big ? 40 : 28, w - x - m, large, name ? "Type its name" : words, C_TEXT);
    int fy = big ? 50 : 36, fh = big ? 40 : 28, in = m + m / 2, room = w - 2 * in - 4;
    screen_round(to, m, fy, w - 2 * m, fh, big ? 6 : 4, C_ROW);
    /* its end when it is longer than the field */
    const char *t = name ? shown.ssid : shown.pass;
    while (*t && screen_label_width(large, t) > room)
        t++;
    screen_label(to, in, fy + fh / 2 + large->cap / 2, large, t, C_TEXT);
    screen_box(to, in + screen_label_width(large, t) + 1, fy + 5, big ? 2 : 1, fh - 10, C_TITLE);
    screen_label(to, m, big ? 110 : 80, small, shown.words, C_BAD);
}

/* The picture (screen_paint_fn). */
static void paint(const screen_canvas_t *to) {
    int w, h;
    screen_grab_size(&w, &h);
    bool big = w >= 480;
    screen_box(to, 0, 0, w, h, C_BACK);
    if (shown.at == AT_LIST || shown.at == AT_LOOKING) {
        paint_list(to, w, h, big);
    } else {
        paint_typing(to, w, big);
        keys_paint(to, &shown.keys);
    }
}

/* Has it drawn again where it changed; false: not yet, the one before is being
   drawn. */
static bool show(void) {
    if (!redraw && memcmp(&now, &shown, sizeof now) == 0)
        return true;
    if (!screen_ready())
        return false;
    int w, h, y0, y1;
    screen_grab_size(&w, &h);
    bool typing = now.at == AT_NAME || now.at == AT_PASS;
    if (redraw || now.at != shown.at || !typing) {
        y0 = 0;
        y1 = h;
        if (!redraw && now.at == shown.at && now.page == shown.page &&
            memcmp(&now.nets, &shown.nets, sizeof now.nets) == 0) {
            /* what is touched alone: its row, and the one before's */
            y0 = h;
            y1 = 0;
            const int two[2] = {now.hit, shown.hit};
            for (int i = 0; i < 2; i++) {
                box_t b = place_of(two[i], now.at);
                if (two[i] == T_NONE)
                    continue;
                y0 = b.y < y0 ? b.y : y0;
                y1 = b.y + b.h > y1 ? b.y + b.h : y1;
            }
        }
    } else {
        (void)keys_differ(&shown.keys, &now.keys, &y0, &y1);
        if (now.hit != shown.hit || strcmp(now.ssid, shown.ssid) != 0 || strcmp(now.pass, shown.pass) != 0 ||
            strcmp(now.words, shown.words) != 0) {
            y0 = 0;
            y1 = y1 > keys_top() ? y1 : keys_top();
        }
    }
    memcpy(&shown, &now, sizeof shown);
    redraw = false;
    if (y0 < y1)
        screen_paint(paint, y0 < 0 ? 0 : y0, y1);
    return true;
}

/* ---- what is done ---------------------------------------------------------------- */

/* Another of its screens. */
static void go(at_t at) {
    now.at = at;
    now.hit = T_NONE;
    now.words[0] = '\0';
    armed = false;
    if (at == AT_NAME || at == AT_PASS)
        keys_start(at == AT_NAME ? "Next" : "Join", !touch_learns());
    now.keys = keys_look();
}

/* The list, what was typed gone. */
static void go_list(void) {
    memset(now.ssid, 0, sizeof now.ssid);
    memset(now.pass, 0, sizeof now.pass);
    now.typed = false;
    go(AT_LIST);
}

/* What is to be joined. */
static wifiui_t join(portal_join_t *out, const char *pass) {
    memset(out, 0, sizeof *out);
    snprintf(out->ssid, sizeof out->ssid, "%s", now.ssid);
    snprintf(out->pass, sizeof out->pass, "%s", pass);
    out->typed = now.typed;
    return WIFIUI_JOIN;
}

/* A thing was touched, and let go there. */
static wifiui_t touched(int what, portal_join_t *out) {
    switch (what) {
    case T_BACK:
        if (now.at == AT_LIST)
            return WIFIUI_CLOSED;
        if (now.at == AT_PASS && now.typed) {   /* to the name again: it may be what is wrong */
            memset(now.pass, 0, sizeof now.pass);
            go(AT_NAME);
        } else {
            go_list();
        }
        return WIFIUI_GOING;
    case T_AGAIN:
        go(AT_LOOKING);
        return WIFIUI_GOING;
    case T_OTHER:
        now.typed = true;
        go(AT_NAME);
        return WIFIUI_GOING;
    case T_MORE:
        now.page = (now.page + 1) % pages(&now);
        return WIFIUI_GOING;
    default:
        break;
    }
    if (what < T_ROW)
        return WIFIUI_GOING;
    const portal_net_t *net = &now.nets.net[now.page * PAGE + what - T_ROW];
    const store_net_t *known = kept(net->ssid);
    snprintf(now.ssid, sizeof now.ssid, "%s", net->ssid);
    now.typed = false;
    if (known || !net->locked)
        return join(out, known ? known->pass : "");
    go(AT_PASS);
    return WIFIUI_GOING;
}

/* The keyboard gave something. */
static wifiui_t key_came(int got, portal_join_t *out) {
    bool name = now.at == AT_NAME;
    char *t = name ? now.ssid : now.pass;
    size_t n = strlen(t), most = name ? NAME_MOST : PASS_MOST;
    now.words[0] = '\0';
    if (got == KEYS_BACK) {
        if (n > 0)
            t[n - 1] = '\0';
    } else if (got != KEYS_DONE) {
        if (n < most)
            t[n] = (char)got;
        else
            snprintf(now.words, sizeof now.words, "%d characters is the most", (int)most);
    } else if (name) {
        if (n == 0)
            snprintf(now.words, sizeof now.words, "Type the network's name first");
        else
            go(AT_PASS);
    } else if (n >= PASS_MIN || (n == 0 && now.typed)) {   /* a hidden one may be open */
        return join(out, now.pass);
    } else {
        snprintf(now.words, sizeof now.words, "A WiFi password has 8 characters or more");
    }
    return WIFIUI_GOING;
}

/* ---- what the setup calls --------------------------------------------------------- */

/* The networks (wifiui.h). */
void wifiui_nets(const portal_nets_t *nets) {
    memcpy(&now.nets, nets, sizeof now.nets);
    now.page = 0;
    if (now.at == AT_LOOKING)
        go(AT_LIST);
}

/* Shows the list (wifiui.h). */
void wifiui_open(const portal_nets_t *nets) {
    memset(&now, 0, sizeof now);
    wifiui_nets(nets);
    go(AT_LIST);
    redraw = true;
    was_down = false;
    touched_ms = to_ms_since_boot(get_absolute_time());
}

/* Goes on (wifiui.h). */
wifiui_t wifiui_step(portal_join_t *out) {
    uint32_t ms = to_ms_since_boot(get_absolute_time());
    wifiui_t want = WIFIUI_GOING;
    touch_poll();
    int x, y;
    bool down = touch_at(&x, &y);
    if (!down)
        armed = true;
    down = down && armed;
    if (down)
        touched_ms = ms;
    bool typing = now.at == AT_NAME || now.at == AT_PASS;
    int at = down ? thing_at(x, y) : T_NONE;
    if (down && !was_down)
        now.hit = at;                    /* a button is what the finger came down on ... */
    else if (down && at != now.hit)
        now.hit = T_NONE;                /* ... and is nothing once it has left it */
    else if (!down && was_down && now.hit != T_NONE) {
        int what = now.hit;
        now.hit = T_NONE;
        want = touched(what, out);
        typing = false;                  /* not the keyboard's */
    }
    was_down = down;
    if (typing) {
        bool keys = down && now.hit == T_NONE;
        int got = keys_touch(keys, x, y, ms);
        now.keys = keys_look();
        if (got)
            want = key_came(got, out);
    }
    if (want == WIFIUI_GOING && ms - touched_ms >= QUIET_MS)
        return WIFIUI_CLOSED;
    bool said = show();
    /* the look around when "Looking" is on the screen: nothing is drawn during it */
    if (now.at == AT_LOOKING && said && screen_ready()) {
        touched_ms = ms;
        return WIFIUI_SCAN;
    }
    return want;
}

/* Not joined (wifiui.h). */
void wifiui_failed(const char *why) {
    const portal_net_t *net = NULL;
    for (int i = 0; i < now.nets.n; i++)
        if (strcmp(now.nets.net[i].ssid, now.ssid) == 0)
            net = &now.nets.net[i];
    bool open = net && !net->locked;
    go(open ? AT_LIST : AT_PASS);        /* an open one has no password to be mended */
    snprintf(now.words, sizeof now.words, "%s%s", why,
             strcmp(why, "Password refused") == 0 ? " - look at it again" : "");
    redraw = true;
    was_down = false;
    touched_ms = to_ms_since_boot(get_absolute_time());
}

/* Ends (wifiui.h). */
void wifiui_close(void) {
    absolute_time_t until = make_timeout_time_ms(500);
    while (!screen_ready() && !time_reached(until))
        sleep_ms(1);
    memset(&now, 0, sizeof now);
    memset(&shown, 0, sizeof shown);
}
