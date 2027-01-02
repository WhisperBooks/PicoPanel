/* home.c - the panel's home screen, and the screen turned off and on (home.h).
   NOT product code. */

#include <stdio.h>
#include <string.h>

#include "pico/stdlib.h"

#include "home.h"
#include "library.h"
#include "licenses.h"
#include "menu.h"
#include "pairui.h"
#include "screen.h"
#include "textui.h"
#include "touch.h"
#include "version.h"
#include "whatsnew.h"

/* Colours: wifiui.c's. */
#define C_BACK 0x101D38
/* The box of what is being sent. */
#define C_ROW 0x1D2C50
/* What is touched. */
#define C_TOUCHED 0x3B5290
/* A button. */
#define C_BUTTON 0x2B3D6B
/* The text. */
#define C_TEXT 0xF7EFDD
/* Text that matters less. */
#define C_DIM 0x9FB0D0
/* The name, a code. */
#define C_TITLE 0xFFBE28

/* What may be touched. */
enum {
    /* Nothing. */
    T_NONE = 0,
    /* "Settings" (menu.c): the one long button at the foot, since delivery 103
       - the brightness, pairing and the details were buttons here, "too
       cramped" (the owner 2026-12-20 20:35). */
    T_SETTINGS,
    /* A reader's code taken away. */
    T_REFUSE,
    /* One past the last. */
    T_END
};

/* What is to be shown, and what the picture shows: core 1 reads the second,
   changed only while screen_ready(). */
static home_facts_t now, shown;
/* What is touched (T_), and what the picture shows as touched. */
static int hit, hit_shown;
/* home_start was called. */
static bool started;
/* The touch chip answers: without it nothing could light a screen that went
   dark by the time alone. */
static bool can_touch;
/* The screen is lit, by this. */
static bool lit;
/* The spike's own screen is on, not the home screen. */
static bool details;
/* "Settings" is on (menu.c), not the home screen: since delivery 103. */
static bool menu;
/* Pairing is on (pairui.c), over "Settings": since delivery 100. */
static bool pairing;
/* The card's books are on (library.c), over "Settings": since delivery 103. */
static bool library;
/* A page of text is on (textui.c; delivery 112): a license's, over "Settings",
   or what is new - over "Settings" too, or over the home screen after an
   update. */
static bool reading;
/* "Settings" is on at "Format Card" by itself (menu_open_format), for a card put
   in: since delivery 123. */
static bool offered;
/* The card that is for (home_offer), and that it is still to be put on. */
static unsigned offer_card;
/* As said. */
static bool offer_due;
/* When it was put on, in ms. */
static uint32_t offered_ms;
/* A touch that begins within this of it does nothing: it was meant for the home
   screen, whose "Settings" is where "Format" now is. */
#define OFFER_MS 1000u
/* A card that is read was put in, its books not shown yet (home_card_in). */
static bool card_new;
/* When a card was put in last, in ms, and that one was: lit for CARD_LIT_MS,
   though a reader is sent something. */
static uint32_t card_ms;
/* As said. */
static bool card_lit;
/* As long as a touch lights it then. */
#define CARD_LIT_MS HOME_SERVED_MS
/* Nothing touched and nothing sent for this long: dark, in ms; 0: never dark
   (home_blank). */
static uint32_t idle_ms = 120000u;

/* A number as its digits, in a text. */
#define DIGITS_(n) #n
/* As said, of what a name stands for. */
#define DIGITS(n) DIGITS_(n)
/* The version, as "About" has it. */
#define VERSION "PicoPanel v" DIGITS(PICOPANEL_MAJOR) "." DIGITS(PICOPANEL_MINOR) "." DIGITS(PICOPANEL_BUILD)
/* WHAT IS NEW (whatsnew.h), under its first line: after an update (the owner's
   words for it, 2026-12-21 10:20: "updated system to PicoPanel v x.x.x") ... */
static const char news_updated[] = "Updated system to " VERSION "\n\n";
/* ... and when it is asked for in "System". */
static const char news_asked[] = VERSION "\n\n";
/* Its words. */
static const char news_text[] = PICOPANEL_NEWS;

/* Puts what is new on: its first line, its words. */
static void news_open(bool updated) {
    const textui_part_t parts[2] = {
        {updated ? news_updated : news_asked, (uint32_t)(updated ? sizeof news_updated : sizeof news_asked) - 1u},
        {news_text, (uint32_t)sizeof news_text - 1u},
    };
    textui_open(updated ? "Updated" : "What's New", parts, 2);
    reading = true;
}
/* All of the picture is to be drawn. */
static bool redraw;
/* Another had the screen: what is here is to be put back. */
static bool stale;
/* The touch from before has ended: the one that lit the screen, or opened it,
   does nothing on it. */
static bool armed;
/* It was touched at the last look: on a button's place, and at all. */
static bool was_down, was_raw;
/* A reader is sent something, or was HOME_LINGER_MS ago at most. */
static bool busy;
/* When a reader was last sent something, in ms. */
static uint32_t served_ms;
/* Since when one is, in ms: a touch from before that does not keep the screen
   lit (delivery 99 - the owner's Presto "appears to take a lot longer" to go
   dark than his ResTouch: touched within the 20 s before, it stayed lit for
   the rest of them). */
static uint32_t busy_ms;
/* From when the time to dark counts, in ms: the start, the last reader gone,
   a code read, something to be seen (home_wake). */
static uint32_t back_ms;
/* When it was last touched, in ms, and whether it ever was. */
static uint32_t touched_ms;
/* As said. */
static bool touched;
/* A touch leaves the spike's own screen only when it begins this long after
   that was put on, in ms (delivery 99: on the owner's ResTouch "Details" did not
   switch to it - whatever counted as a second touch while it was drawn). */
#define DETAILS_MS 600u
/* When the spike's own screen was put on, in ms. */
static uint32_t details_ms;
/* home_wake was called since the screen was last lit: 1 for something to be
   seen, 2 as a touch. For the log's line. */
static int woke;
/* The screen has not been ready since unready_ms, and the log has it. */
static bool unready, unready_said;
/* As said. */
static uint32_t unready_ms;

/* screen_ready - AND THE LOG TOLD WHEN IT IS NOT FOR A SECOND (delivery 99):
   until core 1 has drawn the last picture nothing can be drawn, and the screen
   cannot be made dark. */
static bool ready(void) {
    uint32_t ms = to_ms_since_boot(get_absolute_time());
    if (screen_ready()) {
        if (unready_said)
            printf("screen: ready again, %lu ms after\n", (unsigned long)(ms - unready_ms));
        unready = unready_said = false;
        return true;
    }
    if (!unready) {
        unready = true;
        unready_ms = ms;
    } else if (!unready_said && ms - unready_ms >= 1000u) {
        unready_said = true;
        printf("screen: NOT READY for 1 s - core 1 has not drawn the last picture; nothing is drawn or made dark "
               "until it has\n");
    }
    return false;
}

/* ---- the places --------------------------------------------------------------- */

/* A box. */
typedef struct {
    /* Its left top corner, its size. */
    int x, y, w, h;
} box_t;

/* Where things are, by the picture's size: the Presto's 240 x 240, the
   ResTouch's 480 x 320 - twice as wide, a third higher, so not every measure
   twice. */
typedef struct {
    /* The picture is the wide one. */
    bool big;
    /* The picture's size, the margin at its sides. */
    int w, h, m;
    /* The line the name and the time stand on, and the rule under them. */
    int head, rule;
    /* The first fact's line, how far the next is, where a fact's value begins. */
    int row, row_pitch, value;
    /* The box of what is being sent. */
    box_t box;
    /* Its first line, how far the next is, and how many it has. */
    int line, line_pitch, lines;
    /* The row of buttons. */
    box_t foot;
} lay_t;

/* Works the places out. */
static void layout(lay_t *l) {
    screen_grab_size(&l->w, &l->h);
    l->big = l->w >= 480;
    l->m = l->big ? 12 : 8;
    l->head = l->big ? 32 : 22;
    l->rule = l->big ? 42 : 30;
    l->row = l->big ? 64 : 46;
    l->row_pitch = l->big ? 24 : 17;
    l->value = l->big ? 112 : 66;
    int foot_h = l->big ? 56 : 40, gap = 6, top = l->row + 2 * l->row_pitch + (l->big ? 10 : 8);
    l->foot = (box_t){l->m, l->h - foot_h - gap, l->w - 2 * l->m, foot_h};
    l->box = (box_t){l->m, top, l->w - 2 * l->m, l->foot.y - gap - top};
    l->line = top + (l->big ? 20 : 15);
    l->line_pitch = l->big ? 20 : 16;
    l->lines = (l->box.h - (l->big ? 24 : 18)) / l->line_pitch + 1;   /* the last one's tails inside */
}

/* Where a button is. */
static box_t place_of(const lay_t *l, int what) {
    switch (what) {
    case T_SETTINGS:                     /* all of the foot */
        return l->foot;
    case T_REFUSE: {                     /* in the box, under the code */
        int w = l->big ? 160 : 100, h = l->big ? 40 : 32;
        return (box_t){l->w / 2 - w / 2, l->box.y + l->box.h - h - (l->big ? 8 : 6), w, h};
    }
    default:
        return (box_t){0, 0, 0, 0};
    }
}

/* A thing is there to be touched: "Refuse" only under a reader's code. */
static bool there(const home_facts_t *f, int what) {
    return what == T_REFUSE ? f->code[0] && f->code_refuse : what > T_NONE && what < T_END;
}

/* What is at x, y (T_): nothing on a panel that is not calibrated. */
static int thing_at(int x, int y) {
    lay_t l;
    layout(&l);
    for (int t = T_SETTINGS; t < T_END && !now.blind; t++) {
        box_t b = place_of(&l, t);
        if (there(&now, t) && x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h)
            return t;
    }
    return T_NONE;
}

/* ---- the picture (core 1) --------------------------------------------------- */

/* Text cut to w pixels, two stops at its end when it was. */
static void label_cut(const screen_canvas_t *to, int x, int y, int w, const screen_font_t *font, const char *text,
                      uint32_t rgb) {
    char t[LINK_HOME_HOW + 2];           /* the longest text there is */
    snprintf(t, sizeof t, "%.*s", (int)sizeof t - 1, text);
    for (size_t n = strlen(t); n > 2 && screen_label_width(font, t) > w; n--) {
        t[n - 1] = '\0';
        t[n - 2] = t[n - 3] = '.';
    }
    screen_label(to, x, y, font, t, rgb);
}

/* How strong the WiFi is: four bars, the right end at x, standing on y. */
static void paint_bars(const screen_canvas_t *to, int x, int y, int on, bool big) {
    int u = big ? 2 : 1;
    for (int i = 0; i < 4; i++) {
        int h = (3 + 2 * i) * u;
        screen_box(to, x - (4 - i) * 4 * u, y - h, 3 * u, h, i < on ? C_TEXT : C_TOUCHED);
    }
}

/* A button with its word, lit when it is what is touched. */
static void paint_button(const screen_canvas_t *to, const lay_t *l, int what, const char *word) {
    box_t b = place_of(l, what);
    screen_round(to, b.x, b.y, b.w, b.h, l->big ? 6 : 4, hit_shown == what ? C_TOUCHED : C_BUTTON);
    screen_label_mid(to, b.x + b.w / 2, b.y + b.h / 2, l->big ? FONT_16 : FONT_12, word, C_TEXT);
}

/* A fact: what it is of, and what it is. */
static void paint_fact(const screen_canvas_t *to, const lay_t *l, int i, const char *of, const char *is, int room) {
    const screen_font_t *small = l->big ? FONT_16 : FONT_12;
    int y = l->row + i * l->row_pitch;
    screen_label(to, l->m, y, small, of, C_DIM);
    label_cut(to, l->value, y, l->w - l->m - l->value - room, small, is, C_TEXT);
}

/* The box: a code to be read, large; else WHAT IS PLAYING ON WHICH READER - a
   book, and under it the reader -, or that nothing is, and what was played
   last (delivery 112; "who is sent what" and "Last sent" before, a block of a
   book too: the owner 2026-12-21 10:20, "The details shown here are pointless
   ... Far more useful would be currently playing on which reader"). */
static void paint_box(const screen_canvas_t *to, const lay_t *l) {
    const home_facts_t *f = &shown;
    const screen_font_t *small = l->big ? FONT_16 : FONT_12;
    int in = l->big ? 12 : 8, x = l->box.x + in, w = l->box.w - 2 * in, line = 0;
    screen_round(to, l->box.x, l->box.y, l->box.w, l->box.h, l->big ? 8 : 5, C_ROW);
    if (f->code[0]) {
        label_cut(to, x, l->line, w, small, f->code_what, C_TEXT);
        if (f->code_refuse) {            /* a reader's: higher, "Refuse" under it */
            screen_label_mid(to, l->w / 2, l->line + (l->big ? 34 : 25), FONT_36, f->code, C_TITLE);
            paint_button(to, l, T_REFUSE, "Refuse");
        } else {
            screen_label_mid(to, l->w / 2, l->box.y + l->box.h / 2 + l->line_pitch / 2, FONT_36, f->code, C_TITLE);
        }
        return;
    }
    for (int i = 0; i < f->link.n && line + 1 < l->lines; i++) {
        label_cut(to, x, l->line + line++ * l->line_pitch, w, small, f->link.to[i].what, C_TEXT);
        label_cut(to, x, l->line + line++ * l->line_pitch, w, small, f->link.to[i].how, C_DIM);
    }
    if (f->link.n == 0) {
        label_cut(to, x, l->line, w, small, f->doing[0] ? f->doing : "Nothing is playing",
                  f->doing[0] ? C_TEXT : C_DIM);
        if (f->link.last_what[0] && l->lines >= 5) {
            screen_label(to, x, l->line + 2 * l->line_pitch, small, "Last played", C_DIM);
            label_cut(to, x, l->line + 3 * l->line_pitch, w, small, f->link.last_what, C_TEXT);
            label_cut(to, x, l->line + 4 * l->line_pitch, w, small, f->link.last_how, C_DIM);
        }
        return;
    }
    if (f->link.more > 0 && line < l->lines) {
        char more[24];
        snprintf(more, sizeof more, "and %d more", f->link.more);
        screen_label(to, x, l->line + line * l->line_pitch, small, more, C_DIM);
    } else if (f->doing[0] && line < l->lines) {
        label_cut(to, x, l->line + line * l->line_pitch, w, small, f->doing, C_DIM);
    }
}

/* The picture (screen_paint_fn). */
static void paint(const screen_canvas_t *to) {
    const home_facts_t *f = &shown;
    lay_t l;
    layout(&l);
    const screen_font_t *large = l.big ? FONT_24 : FONT_16, *small = l.big ? FONT_16 : FONT_12;
    char text[48];
    screen_box(to, 0, 0, l.w, l.h, C_BACK);
    /* the name, the time */
    int clock_w = screen_label_width(large, f->clock);
    screen_label(to, l.w - l.m - clock_w, l.head, large, f->clock, C_TEXT);
    label_cut(to, l.m, l.head, l.w - 2 * l.m - clock_w - (clock_w ? l.m : 0), large,
              f->link.name[0] ? f->link.name : "PicoPanel", C_TITLE);
    screen_box(to, l.m, l.rule, l.w - 2 * l.m, l.big ? 2 : 1, C_ROW);
    /* the books, the WiFi, the readers */
    if (f->link.books < 0)
        snprintf(text, sizeof text, "%.31s", f->link.state);
    else if (f->link.books == 0)
        snprintf(text, sizeof text, "none on the card");
    else
        snprintf(text, sizeof text, "%d on the card", f->link.books);
    paint_fact(to, &l, 0, "Books", text, 0);
    paint_fact(to, &l, 1, "WiFi", f->wifi, l.big ? 44 : 24);
    if (f->bars > 0)
        paint_bars(to, l.w - l.m, l.row + l.row_pitch, f->bars, l.big);
    if (f->link.paired == 0)
        snprintf(text, sizeof text, "none paired yet");
    else
        snprintf(text, sizeof text, "%d paired", f->link.paired);
    paint_fact(to, &l, 2, "Readers", text, 0);
    paint_box(to, &l);
    /* the buttons */
    if (f->blind) {
        screen_label_mid(to, l.w / 2, l.foot.y + l.foot.h / 2, small, "Touch not calibrated: /touch/aim", C_DIM);
        return;
    }
    paint_button(to, &l, T_SETTINGS, "Settings");
}

/* Draws it again where it changed; not yet when the one before is being drawn. */
static void show(void) {
    if (!redraw && hit == hit_shown && memcmp(&now, &shown, sizeof now) == 0)
        return;
    if (!ready())
        return;
    lay_t l;
    layout(&l);
    int y0 = l.h, y1 = 0;
    const home_facts_t *a = &now, *b = &shown;
    if (strcmp(a->link.name, b->link.name) != 0 || strcmp(a->clock, b->clock) != 0) {
        y0 = 0;
        y1 = l.rule;
    }
    if (a->link.books != b->link.books || strcmp(a->link.state, b->link.state) != 0 ||
        strcmp(a->wifi, b->wifi) != 0 || a->bars != b->bars || a->link.paired != b->link.paired) {
        y0 = y0 < l.rule ? y0 : l.rule;
        y1 = l.box.y;
    }
    if ((hit != hit_shown && hit != T_REFUSE && hit_shown != T_REFUSE) || a->blind != b->blind) {
        y0 = y0 < l.foot.y ? y0 : l.foot.y;
        y1 = l.foot.y + l.foot.h;
    }
    if (hit != hit_shown && (hit == T_REFUSE || hit_shown == T_REFUSE)) {   /* in the box */
        y0 = y0 < l.box.y ? y0 : l.box.y;
        y1 = y1 > l.box.y + l.box.h ? y1 : l.box.y + l.box.h;
    }
    if (a->link.n != b->link.n || a->link.more != b->link.more ||
        memcmp(a->link.to, b->link.to, sizeof a->link.to) != 0 ||
        strcmp(a->link.last_what, b->link.last_what) != 0 || strcmp(a->link.last_how, b->link.last_how) != 0 ||
        strcmp(a->doing, b->doing) != 0 || strcmp(a->code, b->code) != 0 ||
        strcmp(a->code_what, b->code_what) != 0 || a->code_refuse != b->code_refuse) {
        y0 = y0 < l.box.y ? y0 : l.box.y;
        y1 = y1 > l.box.y + l.box.h ? y1 : l.box.y + l.box.h;
    }
    if (y0 >= y1)                        /* something else differs: all of it */
        redraw = true;
    if (redraw) {
        y0 = 0;
        y1 = l.h;
    }
    memcpy(&shown, &now, sizeof shown);
    hit_shown = hit;
    redraw = false;
    if (y0 < y1)
        screen_paint(paint, y0, y1);
}

/* ---- what the main loop calls ------------------------------------------------- */

/* Starts it (home.h). */
void home_start(void) {
    can_touch = touch_start();
    started = true;
    lit = true;                          /* the splash is: the first step draws over it */
    details = false;
    menu = false;
    offered = false;
    pairing = false;
    library = false;
    reading = false;
    redraw = true;
    stale = false;
    armed = false;
    was_down = was_raw = false;
    busy = touched = false;
    hit = hit_shown = T_NONE;
    back_ms = to_ms_since_boot(get_absolute_time());
}

/* The facts (home.h). */
home_facts_t *home_facts(void) {
    return &now;
}

/* It is dark (home.h). */
bool home_dark(void) {
    return !lit;
}

/* Dark by the time alone (home.h). */
bool home_resting(void) {
    return !lit && !busy;
}

/* The home screen's facts are wanted (home.h). */
bool home_front(void) {
    return started && !details;
}

/* The spike's own screen draws (home.h). */
bool home_details(void) {
    return !started || (details && lit);
}

/* The page for a card put in is off, by something else than its answer: it is to
   be put on again. */
static void offer_later(void) {
    if (offered) {
        offer_due = true;
        menu_close_format();
    }
    offered = false;
}

/* The page for a card put in is over: what it came over is on again. */
static void uncover(void) {
    offered = false;
    menu_close_format();
    redraw = true;
    armed = false;
    was_down = false;
    hit = T_NONE;
}

/* Every page goes, the home screen is next. */
static void leave_pages(void) {
    offer_later();
    if (pairing)
        pairui_close();                  /* what was typed wiped */
    pairing = library = reading = menu = details = false;
    redraw = true;
    armed = false;
    was_down = false;
    hit = T_NONE;
}

/* A card was put in: the screen is for it now. */
static void light_for_card(void) {
    card_ms = to_ms_since_boot(get_absolute_time());
    card_lit = true;
    if (lit)
        back_ms = card_ms;               /* nothing to light: the time to dark counts from here */
    else
        home_wake(false);
}

/* A card that nothing here reads (home.h). */
void home_offer(unsigned card) {
    if (card == offer_card)
        return;
    offer_card = card;
    if (offered) {                       /* the one it was on for is gone */
        printf("screen: the card is gone - \"Format Card\" left\n");
        uncover();
    }
    offer_due = card != 0;
    if (offer_due && can_touch && !now.blind) {
        if (details)                     /* the spike's own screen goes */
            redraw = true;
        details = false;
        light_for_card();
    }
}

/* Any other card (home.h). */
void home_card_in(void) {
    if (!started)
        return;
    printf("screen: a card was put in - the home screen, then its books\n");
    leave_pages();
    light_for_card();
    card_new = true;
}

/* The spike's own screen, lit (home.h). */
void home_to_details(void) {
    offer_later();
    if (pairing)
        pairui_close();
    pairing = false;
    library = false;
    reading = false;
    menu = false;
    details = true;
    lit = true;
    stale = false;
    hit = T_NONE;
    back_ms = details_ms = to_ms_since_boot(get_absolute_time());
}

/* How long it stays lit (home.h). */
void home_blank(int minutes) {
    idle_ms = minutes > 0 ? (uint32_t)minutes * 60000u : 0u;
}

/* New firmware has proved itself (home.h): what is new, over whatever was -
   lit for it as for anything to be seen (the caller's show_status wakes it). */
void home_updated(void) {
    if (!started)
        return;
    offer_later();
    if (pairing)
        pairui_close();
    pairing = false;
    library = false;
    menu = false;
    details = false;
    news_open(true);
    redraw = true;
    was_down = false;
    hit = T_NONE;
    printf("screen: what is new (after the update)\n");
}

/* Another had the screen (home.h). */
void home_redraw(void) {
    stale = true;
}

/* Something is to be seen (home.h). */
void home_wake(bool as_touched) {
    uint32_t ms = to_ms_since_boot(get_absolute_time());
    back_ms = ms;
    if (as_touched) {
        touched_ms = ms;
        touched = true;
    }
    woke = as_touched ? 2 : woke ? woke : 1;
    if (!details)
        stale = true;                    /* the home screen: drawn by the next step */
    else if (!busy || as_touched)
        lit = true;                      /* the spike's own: drawn by who calls this, at once */
}

/* Each time round (home.h). */
home_want_t home_step(bool served, bool hold) {
    uint32_t ms = to_ms_since_boot(get_absolute_time());
    home_want_t want = HOME_NOTHING;
    if (!started)
        return want;
    touch_slow(!lit);
    touch_poll();
    int rx, ry, x = 0, y = 0;
    bool raw = can_touch && touch_raw(&rx, &ry);   /* anything at all: it lights a panel not calibrated too */
    bool down = raw && touch_at(&x, &y);
    if (!raw)
        armed = true;
    if (raw) {
        touched_ms = ms;
        touched = true;
        if (lit)
            card_new = false;            /* who is at the panel goes where he likes */
    }
    /* a reader sent something: until HOME_LINGER_MS after the last of it */
    if (served) {
        served_ms = ms;
        if (!busy)
            busy_ms = ms;
        busy = true;
    } else if (busy && ms - served_ms >= HOME_LINGER_MS) {
        busy = false;
        back_ms = ms;                    /* brought back: the time to dark counts from here */
    }
    if (hold)
        back_ms = ms;                    /* and from when a code has gone, a timing has ended */
    bool since_touch = touched && (int32_t)(touched_ms - back_ms) > 0;
    /* a page is open: who touched it last is at the panel still, and a reader
       that comes does not take the screen from under the finger (delivery 112) */
    bool at_a_page = menu || pairing || library || reading || offered;
    bool touched_busy = busy && touched && (at_a_page || (int32_t)(touched_ms - busy_ms) >= 0);
    if (card_lit && ms - card_ms >= CARD_LIT_MS)
        card_lit = false;                /* a card put in: for a while whatever a reader is sent */
    bool want_lit = hold || idle_ms == 0 || card_lit ? true
                  : busy ? touched_busy && ms - touched_ms < HOME_SERVED_MS
                  : !can_touch || ms - (since_touch ? touched_ms : back_ms) < idle_ms;
    if (want_lit && !lit) {
        /* WHY, IN THE LOG (delivery 99): each time the screen is lit or made dark */
        char words[120];                 /* the touch's tally here too (100): what it read while it was dark */
        touch_words(words, sizeof words);
        if (raw)
            printf("screen: lit - touched at %d, %d of the panel's own numbers; brightness %d; touch: %s\n", rx,
                   ry, now.bright, words);
        else
            printf("screen: lit - %s; brightness %d; touch: %s\n",
                   hold ? "a code is on it, or a timing runs"
                   : woke == 2 ? "asked for (/grab)"
                   : woke == 1 ? "something to be seen"
                   : "no reader has been sent anything for 3 s",
                   now.bright, words);
        woke = 0;
        lit = true;
        redraw = true;
        stale = false;
        armed = !raw;                    /* the touch that lit it does nothing more */
        was_down = false;
        was_raw = raw;
        hit = T_NONE;
        details_ms = ms;
        if (details)
            return HOME_DETAILS;
    } else if (!want_lit && lit) {
        if (!ready() || !screen_post(SCREEN_OFF, NULL, 0))
            return want;                 /* the picture before is being drawn: the next time round */
        char words[120], why[64];
        touch_words(words, sizeof words);
        snprintf(why, sizeof why, "nothing touched, nothing sent for %lu min", (unsigned long)(idle_ms / 60000u));
        printf("screen: dark - %s; touch: %s\n",
               !busy ? why
               : touched_busy ? "a reader is sent something, 20 s after the touch"
               : "a reader is sent something", words);
        woke = 0;
        lit = false;
        stale = false;
        hit = T_NONE;
        was_down = false;
        if (!busy) {                     /* left alone for its time: the home screen at the next light -
                                            pairing is over, what was typed wiped */
            if (pairing)
                pairui_close();
            pairing = false;
            library = false;
            reading = false;
            offer_later();
            menu = false;
            card_new = false;
        }
    }
    if (!lit) {
        if (stale && ready() && screen_post(SCREEN_OFF, NULL, 0))
            stale = false;               /* another lit it: dark again */
        was_raw = raw;
        return want;
    }
    if (stale) {                         /* another had it: back */
        stale = false;
        redraw = true;
        armed = !raw;                    /* a finger still down from the other's screen presses nothing here */
        was_down = false;
        hit = T_NONE;
        if (details)
            return HOME_DETAILS;
    }
    if (details) {
        /* a touch, a new one, leaves the spike's screen for the home screen */
        if (raw && armed && !was_raw && ms - details_ms >= DETAILS_MS) {
            printf("screen: the home screen again - touched at %d, %d of the panel's own numbers, %lu ms after "
                   "the details\n", rx, ry, (unsigned long)(ms - details_ms));
            details = false;
            redraw = true;
            armed = false;
            was_down = false;
            hit = T_NONE;
        }
        was_raw = raw;
        if (details)
            return want;
    }
    bool quiet = !raw && !was_raw;       /* the page on has had the finger's leaving */
    was_raw = raw;
    /* A CARD PUT IN THAT NOTHING HERE READS: its page, over whatever is on */
    if (offer_due && quiet && !now.code[0] && !now.blind && can_touch && menu_facts()->card[0]) {
        printf("screen: \"Format Card\" by itself - a card that is not read was put in\n");
        offer_due = false;
        offered = true;
        offered_ms = back_ms = ms;       /* the time to dark counts from here */
        menu_open_format();
        was_down = false;
        hit = T_NONE;
    }
    /* ANY OTHER CARD PUT IN: its books, once there is one */
    if (card_new && quiet && !now.code[0] && now.link.books > 0 && can_touch && !now.blind) {
        printf("screen: library (a card was put in)\n");
        card_new = false;
        library = true;
        library_open();
    }
    if (offered && raw && ms - offered_ms < OFFER_MS)
        armed = false;
    down = down && armed;
    /* "SETTINGS" (menu.c; delivery 103) AND, OVER IT, PAIRING (pairui.c; 100) OR
       THE CARD'S BOOKS (library.c; 103) have the screen: their own steps - until
       they are left, or a code is to be read, which the home screen shows */
    if (offered && !now.code[0]) {
        /* "Format Card" by itself, over the page that is on */
        if (redraw)
            menu_redraw();
        redraw = false;
        switch (menu_step(down, x, y)) {
        case MENU_FORMAT:                /* answered: the home screen stands after */
            leave_pages();
            offer_due = false;
            return HOME_FORMAT;          /* main.c does it */
        case MENU_BACK:
            printf("screen: \"Format Card\" left - the card stays as it is\n");
            uncover();
            return want;                 /* what it came over, drawn by the next step */
        default:
            return want;
        }
    }
    if ((menu || pairing || library || reading || offered) && now.code[0]) {
        if (pairing)
            pairui_close();
        offer_later();
        pairing = library = reading = menu = false;
        redraw = true;
        armed = !raw;
        down = false;
    } else if (reading) {
        /* A PAGE OF TEXT (textui.c; delivery 112): a license's or what is new,
           over "Settings" - or what is new over the home screen, after an update */
        if (redraw)
            textui_redraw();
        redraw = false;
        if (textui_step(down, x, y))
            return want;
        printf("screen: text left\n");
        reading = false;
        if (menu) {                      /* back to the page it was opened from */
            menu_redraw();
            return want;
        }
        redraw = true;                   /* the home screen, drawn below */
        down = false;
        was_down = false;
    } else if (pairing) {
        if (redraw)
            pairui_redraw();
        redraw = false;
        if (pairui_step(down, x, y))
            return want;
        printf("screen: pairing left\n");
        pairing = false;                 /* back to "Settings", which it was opened from */
        menu_redraw();
        return want;
    } else if (library) {
        if (redraw)
            library_redraw();
        redraw = false;
        if (library_step(down, x, y))
            return want;
        printf("screen: library left\n");
        library = false;
        if (menu) {                      /* back to "Settings", which it was opened from */
            menu_redraw();
            return want;
        }
        redraw = true;                   /* a card's, put in: the home screen, drawn below */
        down = false;
        was_down = false;
    } else if (menu) {
        if (redraw)
            menu_redraw();
        redraw = false;
        switch (menu_step(down, x, y)) {
        case MENU_LIBRARY:
            printf("screen: library (touched)\n");
            library = true;
            library_open();
            return want;
        case MENU_FACTORY:               /* main.c does it, the details' screen then on (home_to_details) */
            return HOME_FACTORY;
        case MENU_FORMAT:                /* main.c does it (delivery 122) */
            return HOME_FORMAT;
        case MENU_PAIRINGS:
            printf("screen: pairing (touched)\n");
            pairing = true;
            pairui_open();
            return want;
        case MENU_DETAILS:
            printf("screen: the details (touched)\n");
            menu = false;                /* a touch on them leads to the home screen */
            details = true;
            details_ms = ms;
            was_down = false;
            return HOME_DETAILS;
        case MENU_DIMMER:
            return HOME_DIMMER;
        case MENU_BRIGHTER:
            return HOME_BRIGHTER;
        case MENU_SOONER:
            return HOME_SOONER;
        case MENU_LATER:
            return HOME_LATER;
        case MENU_NEWS:
            printf("screen: what is new (touched)\n");
            news_open(false);
            return want;
        case MENU_LICENSE: {
            const license_t *l = licenses_at(menu_license());
            if (l) {
                printf("screen: license %d (touched)\n", menu_license() + 1);
                textui_open(l->name, l->parts, l->n);
                reading = true;
            }
            return want;
        }
        case MENU_BACK:
            printf("screen: settings left\n");
            menu = false;
            redraw = true;
            down = false;
            was_down = false;
            break;                       /* the home screen, drawn below */
        default:
            return want;
        }
    }
    /* a button is what the finger came down on, nothing once it has left it,
       and counts when it is let go there */
    int at = down ? thing_at(x, y) : T_NONE;
    if (down && !was_down) {
        hit = at;
    } else if (down && at != hit) {
        hit = T_NONE;
    } else if (!down && was_down && hit != T_NONE) {
        int what = hit;
        hit = T_NONE;
        was_down = false;
        if (what == T_SETTINGS) {
            printf("screen: settings (touched)\n");
            menu = true;
            menu_open();
            return want;
        }
        if (what == T_REFUSE)
            want = HOME_REFUSE;
    }
    was_down = down;
    show();
    return want;
}
