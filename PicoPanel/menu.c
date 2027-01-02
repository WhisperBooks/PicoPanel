/* menu.c - the panel's "Settings" (menu.h). NOT product code. */

#include <stdio.h>
#include <string.h>

#include "pico/stdlib.h"

#include "licenses.h"
#include "menu.h"
#include "screen.h"

/* Colours: wifiui.c's. */
#define C_BACK 0x101D38
/* A row that is set where it stands. */
#define C_ROW 0x1D2C50
/* What is touched. */
#define C_TOUCHED 0x3B5290
/* A button, a row that leads on. */
#define C_BUTTON 0x2B3D6B
/* The text. */
#define C_TEXT 0xF7EFDD
/* Text that matters less. */
#define C_DIM 0x9FB0D0
/* The title. */
#define C_TITLE 0xFFBE28

/* "Reset", "Format": what erases. */
#define C_DANGER 0x9C2F2F

/* Its pages. */
typedef enum {
    /* "Settings": where it opens. */
    P_SETTINGS = 0,
    /* "System". */
    P_SYSTEM,
    /* "Device", under "System" (delivery 112). */
    P_DEVICE,
    /* "About": the panel's facts. */
    P_ABOUT,
    /* "Factory Reset": what goes, "Cancel", "Reset". */
    P_RESET,
    /* "Format Card": what is on it, "Cancel", "Format" (delivery 122). */
    P_FORMAT,
    /* "Licenses": whose there are - its rows are licenses.h's, not `items`'. */
    P_LICENSES
} page_t;

/* What a row is. */
typedef enum {
    /* It leads on, home.c does it: all of it is a button. */
    K_GO = 0,
    /* It leads to another page here: a button too. */
    K_PAGE,
    /* The brightness: its word, minus, its figure, plus. */
    K_BRIGHT,
    /* How long the screen stays lit untouched: the same (delivery 112). */
    K_BLANK,
    /* To come: its word, not to be touched. */
    K_LATER
} kind_t;

/* A page's rows at most. */
#define ROWS 5
/* DEVELOPER MODE (the owner 2026-12-20 20:55: "The About page should also have
   a 7 tap hidden "Enable Developer Mode" function"; 20:56: "The about menu
   should also say if Dev mode is enabled (only if it is) with another 7 taps to
   disable it"): "About" touched this many times - ANYWHERE BETWEEN ITS TITLE AND
   "BACK" since delivery 106; its first line alone before, a strip 6 mm high on
   the Presto, and a touch beside it began the count anew without a word (the
   owner 21:29: "About doesn't set dev mode") ... */
#define SECRET_TAPS 7
/* ... each within this of the one before, in ms. It is off when the panel
   starts (kept nowhere). */
#define SECRET_MS 3000u
/* From this many touches on, a line there says how many more it takes: what is
   counted can be seen. */
#define SECRET_HINT 3

/* THE THINGS, page by page in their order - a new one is a line here. ROWS of
   them are shown; a page with more has "More" beside "Back", which shows the
   next ROWS, and the first again after the last.
   SINCE DELIVERY 112 NO PAGE OF THESE HAS MORE THAN ROWS (the owner 2026-12-21
   10:20: "Add a Screen Blank menu item like the brightness one"; "Details now
   needs moving"; "Settings is a little on the long side so add a "Device"
   submenu. That can then contain Details, Account, Update and Factory Reset";
   "Licenses - add them to the button - a submenu if needed"): "Device" is
   under "System" - beside it in "Settings" that page would have six. */
static const struct {
    /* The page it is on. */
    page_t on;
    /* Its word. */
    const char *word;
    /* What it is. */
    kind_t kind;
    /* What a touch of it gives back (K_GO: a menu_want_t), or leads to (K_PAGE:
       a page_t). */
    int does;
} items[] = {
    {P_SETTINGS, "Library...", K_GO, MENU_LIBRARY},
    {P_SETTINGS, "Paired Readers...", K_GO, MENU_PAIRINGS},   /* "Pairings..." until 107: the owner 21:49 */
    {P_SETTINGS, "Brightness", K_BRIGHT, 0},
    {P_SETTINGS, "Screen Blank", K_BLANK, 0},
    {P_SETTINGS, "System...", K_PAGE, P_SYSTEM},
    {P_SYSTEM, "About", K_PAGE, P_ABOUT},
    {P_SYSTEM, "What's New", K_GO, MENU_NEWS},        /* what an update shows by itself, to be read again */
    {P_SYSTEM, "Licenses...", K_PAGE, P_LICENSES},    /* licenses/ shown (the owner 2026-12-20 20:58) */
    {P_SYSTEM, "Device...", K_PAGE, P_DEVICE},
    {P_SYSTEM, "Send Log", K_LATER, 0},
    {P_DEVICE, "Details", K_GO, MENU_DETAILS},
    {P_DEVICE, "Account", K_LATER, 0},
    {P_DEVICE, "Update", K_LATER, 0},    /* new firmware from the website, one day (update.h takes one now) */
    {P_DEVICE, "Format Card", K_PAGE, P_FORMAT},   /* the owner 2026-12-31 17:04: "it needs to go in PicoPanel" */
    {P_DEVICE, "Factory Reset", K_PAGE, P_RESET},
};
/* How many there are. */
#define ITEMS ((int)(sizeof items / sizeof items[0]))

/* A page's title, and the page "Back" leads to (P_SETTINGS's: out). */
static const struct {
    /* As said. */
    const char *title;
    /* As said. */
    page_t back;
} pages[] = {
    [P_SETTINGS] = {"Settings", P_SETTINGS},
    [P_SYSTEM] = {"System", P_SETTINGS},
    [P_DEVICE] = {"Device", P_SYSTEM},
    [P_ABOUT] = {"About", P_SYSTEM},
    [P_RESET] = {"Factory Reset", P_DEVICE},
    [P_FORMAT] = {"Format Card", P_DEVICE},
    [P_LICENSES] = {"Licenses", P_SYSTEM},
};

/* What may be touched. */
enum {
    /* Nothing. */
    T_NONE = 0,
    /* "Back" ("Cancel" before a reset or a format). */
    T_BACK,
    /* "Reset" or "Format", when it can be done. */
    T_DO,
    /* "More", on a page of more than ROWS things. */
    T_MORE,
    /* The brightness's minus and plus. */
    T_MINUS,
    /* As said. */
    T_PLUS,
    /* The screen's time: sooner dark, and later. */
    T_SOONER,
    /* As said. */
    T_LATER,
    /* "About"'s page, between its title and "Back": developer mode's hidden place. */
    T_SECRET,
    /* A row that leads on: T_ITEM + its row on the page. */
    T_ITEM
};

/* What the picture is made from. */
typedef struct {
    /* The page (page_t), and the first of its things that is shown. */
    int page, first;
    /* What is touched (T_). */
    int hit;
    /* "Format Card" is on by itself, for a card put in (menu_open_format). */
    bool offered;
    /* Developer mode is on. */
    bool dev;
    /* The touches it still takes to turn it on or off, when that is to be said
       (SECRET_HINT); 0: nothing said. */
    int more;
    /* The panel's facts (menu.h). */
    menu_facts_t f;
} menu_t;

/* What is to be shown, and what the picture shows: core 1 reads the second,
   changed only while screen_ready(). */
static menu_t now, shown;
/* `now` as it was when "Format Card" came over it by itself. */
static menu_t covered;
/* All of the picture is to be drawn. */
static bool redraw;
/* It was touched at the last look. */
static bool was_down;
/* The license last touched in "Licenses" (menu_license). */
static int picked;
/* The hidden place's touches so far, and when the last was, in ms. */
static int taps;
/* As said. */
static uint32_t tap_ms;

/* A box. */
typedef struct {
    /* Its left top corner, its size. */
    int x, y, w, h;
} box_t;

/* Where things are, by the picture's size: the Presto's 240 x 240 (the main
   panel), the ResTouch's 480 x 320. */
typedef struct {
    /* The picture is the wide one. */
    bool big;
    /* The picture's size, the margin at its sides. */
    int w, h, m;
    /* The line the title stands on, and the rule under it. */
    int head, rule;
    /* The first row's top, a row's height, how far the next is: ROWS of them. */
    int row, row_h, row_pitch;
    /* "Back": its top and height. */
    int foot, foot_h;
} lay_t;

/* Works the places out. */
static void layout(lay_t *l) {
    screen_grab_size(&l->w, &l->h);
    l->big = l->w >= 480;
    l->m = l->big ? 12 : 8;
    l->head = l->big ? 32 : 22;
    l->rule = l->big ? 42 : 30;
    l->row = l->big ? 50 : 36;
    l->row_h = l->big ? 38 : 28;
    l->row_pitch = l->big ? 42 : 31;
    l->foot_h = l->big ? 52 : 40;
    l->foot = l->h - l->foot_h - (l->big ? 4 : 6);
}

/* The n-th thing of a page; -1: it has not as many. "Licenses"' things are the
   licenses themselves (licenses.h): ITEMS and on, in their order. */
static int item_of(int page, int n) {
    if (page == P_LICENSES)
        return n >= 0 && n < licenses_count() ? ITEMS + n : -1;
    for (int i = 0; i < ITEMS; i++)
        if ((int)items[i].on == page && n-- == 0)
            return i;
    return -1;
}

/* What thing i is: a license leads on, as a row of K_GO. */
static kind_t kind_of(int i) {
    return i >= ITEMS ? K_GO : items[i].kind;
}

/* Its word: a license's name. */
static const char *word_of(int i) {
    return i >= ITEMS ? licenses_at(i - ITEMS)->name : items[i].word;
}

/* What a touch of it gives back or leads to (items' `does`). */
static int does_of(int i) {
    return i >= ITEMS ? MENU_LICENSE : items[i].does;
}

/* Where a row is. */
static box_t row_of(const lay_t *l, int i) {
    return (box_t){l->m, l->row + i * l->row_pitch, l->w - 2 * l->m, l->row_h};
}

/* m's page asks before it erases, and it can be done now: "Cancel" and the
   word that does it stand at its foot. */
static bool asks(const menu_t *m) {
    return (m->page == P_RESET && !m->f.reset_why[0]) || (m->page == P_FORMAT && !m->f.format_why[0]);
}

/* Where a thing of m's page is: nothing (no width) when it is not there. */
static box_t place_of(const lay_t *l, const menu_t *m, int what) {
    int side = l->big ? 72 : 44, between = l->big ? 76 : 44, in = 2, gap = l->big ? 12 : 8;
    box_t foot = {l->m, l->foot, l->w - 2 * l->m, l->foot_h};
    bool ask = asks(m);                                    /* "Cancel" and "Reset" share the foot */
    bool more = item_of(m->page, ROWS) >= 0;               /* as "Back" and "More" do */
    if (what == T_BACK) {
        if (ask || more)
            foot.w = (foot.w - gap) / 2;
        return foot;
    }
    if ((what == T_DO && ask) || (what == T_MORE && more)) {
        int w = (foot.w - gap) / 2;
        return (box_t){foot.x + foot.w - w, foot.y, w, foot.h};
    }
    if (what == T_SECRET && m->page == P_ABOUT)          /* all between the rule and the foot */
        return (box_t){0, l->rule, l->w, l->foot - l->rule};
    for (int row = 0; row < ROWS; row++) {
        int i = item_of(m->page, m->first + row);
        if (i < 0)
            break;
        box_t b = row_of(l, row);
        if (what == T_ITEM + row && (kind_of(i) == K_GO || kind_of(i) == K_PAGE))
            return b;
        if ((kind_of(i) == K_BRIGHT && what == T_PLUS) || (kind_of(i) == K_BLANK && what == T_LATER))
            return (box_t){b.x + b.w - in - side, b.y + in, side, b.h - 2 * in};
        if ((kind_of(i) == K_BRIGHT && what == T_MINUS) || (kind_of(i) == K_BLANK && what == T_SOONER))
            return (box_t){b.x + b.w - in - 2 * side - between, b.y + in, side, b.h - 2 * in};
    }
    return (box_t){0, 0, 0, 0};
}

/* What is at x, y (T_). */
static int thing_at(int x, int y) {
    lay_t l;
    layout(&l);
    for (int t = T_BACK; t < T_ITEM + ROWS; t++) {
        box_t b = place_of(&l, &now, t);
        if (b.w > 0 && x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h)
            return t;
    }
    return T_NONE;
}

/* ---- the picture (core 1) --------------------------------------------------- */

/* A minus or a plus on a button: drawn, the font's are thin. */
static void paint_sign(const screen_canvas_t *to, const lay_t *l, int what, bool faint) {
    box_t b = place_of(l, &shown, what);
    int u = l->big ? 2 : 1, cx = b.x + b.w / 2, cy = b.y + b.h / 2;
    uint32_t rgb = faint ? C_TOUCHED : C_TEXT;
    screen_round(to, b.x, b.y, b.w, b.h, l->big ? 6 : 4, shown.hit == what ? C_TOUCHED : C_BUTTON);
    screen_box(to, cx - 6 * u, cy - u, 12 * u, 2 * u, rgb);
    if (what == T_PLUS || what == T_LATER)
        screen_box(to, cx - u, cy - 6 * u, 2 * u, 12 * u, rgb);
}

/* A row that is set where it stands: its word, a minus, what it is at, a plus;
   each sign faint when it leads no further. */
static void paint_set(const screen_canvas_t *to, const lay_t *l, box_t b, const char *word, int less, int more,
                      const char *at, bool least, bool most) {
    const screen_font_t *small = l->big ? FONT_16 : FONT_12;
    box_t minus = place_of(l, &shown, less), plus = place_of(l, &shown, more);
    screen_round(to, b.x, b.y, b.w, b.h, l->big ? 6 : 4, C_ROW);
    screen_label(to, b.x + l->m, b.y + b.h / 2 + (l->big ? 6 : 4), small, word, C_TEXT);
    paint_sign(to, l, less, least);
    paint_sign(to, l, more, most);
    screen_label_mid(to, (minus.x + minus.w + plus.x) / 2, b.y + b.h / 2, small, at, C_TEXT);
}

/* A button at the foot with its word. */
static void paint_foot(const screen_canvas_t *to, const lay_t *l, int what, const char *word, uint32_t rgb) {
    box_t b = place_of(l, &shown, what);
    if (b.w <= 0)
        return;
    screen_round(to, b.x, b.y, b.w, b.h, l->big ? 6 : 4, shown.hit == what ? C_TOUCHED : rgb);
    screen_label_mid(to, b.x + b.w / 2, b.y + b.h / 2, l->big ? FONT_16 : FONT_12, word, C_TEXT);
}

/* A page's rows. */
static void paint_rows(const screen_canvas_t *to, const lay_t *l) {
    const screen_font_t *small = l->big ? FONT_16 : FONT_12;
    char text[20];
    for (int row = 0; row < ROWS; row++) {
        int i = item_of(shown.page, shown.first + row);
        if (i < 0)
            break;
        box_t b = row_of(l, row);
        int base = b.y + b.h / 2 + (l->big ? 6 : 4), r = l->big ? 6 : 4;
        switch (kind_of(i)) {
        case K_GO:
        case K_PAGE:                     /* (cut: a license's name can be longer than the row) */
            screen_round(to, b.x, b.y, b.w, b.h, r, shown.hit == T_ITEM + row ? C_TOUCHED : C_BUTTON);
            screen_label_cut(to, b.x + l->m, base, b.w - 2 * l->m, small, word_of(i), C_TEXT);
            break;
        case K_LATER:                    /* there, and plainly not yet */
            screen_round(to, b.x, b.y, b.w, b.h, r, C_ROW);
            screen_label(to, b.x + l->m, base, small, word_of(i), C_DIM);
            screen_label(to, b.x + b.w - l->m - screen_label_width(small, "to come"), base, small, "to come",
                         C_TOUCHED);
            break;
        case K_BRIGHT:
            snprintf(text, sizeof text, "%d%%", shown.f.bright);
            paint_set(to, l, b, word_of(i), T_MINUS, T_PLUS, text, shown.f.bright <= 1, shown.f.bright >= 100);
            break;
        case K_BLANK:                    /* minutes; none: the screen is never made dark */
            if (shown.f.blank > 0)
                snprintf(text, sizeof text, "%d min", shown.f.blank);
            else
                snprintf(text, sizeof text, "Never");
            paint_set(to, l, b, word_of(i), T_SOONER, T_LATER, text, shown.f.blank_least, shown.f.blank_most);
            break;
        }
    }
}

/* The picture (screen_paint_fn). */
static void paint(const screen_canvas_t *to) {
    lay_t l;
    layout(&l);
    const screen_font_t *large = l.big ? FONT_24 : FONT_16, *small = l.big ? FONT_16 : FONT_12;
    int pitch = l.big ? 28 : 20, text_w = l.w - 2 * l.m, y = l.row + (l.big ? 18 : 14);
    screen_box(to, 0, 0, l.w, l.h, C_BACK);
    screen_label(to, l.m, l.head, large, pages[shown.page].title, C_TITLE);
    screen_box(to, l.m, l.rule, l.w - 2 * l.m, l.big ? 2 : 1, C_ROW);
    if (shown.page == P_ABOUT) {
        for (int i = 0; i < MENU_ABOUT; i++)
            screen_label_cut(to, l.m, y + i * pitch, text_w, small, shown.f.about[i], i == 0 ? C_TEXT : C_DIM);
        if (shown.more) {                /* the count, where the line that says it is on stands */
            char text[MENU_LINE];
            snprintf(text, sizeof text, "%d more: developer mode %s", shown.more, shown.dev ? "off" : "on");
            screen_label(to, l.m, y + MENU_ABOUT * pitch, small, text, C_DIM);
        } else if (shown.dev) {
            screen_label(to, l.m, y + MENU_ABOUT * pitch, small, "Developer mode is on", C_TITLE);
        }
    } else if (shown.page == P_RESET && shown.f.reset_why[0]) {
        screen_label(to, l.m, y, small, "Not now.", C_TEXT);
        screen_label_words(to, l.m, y + pitch, text_w, pitch, small, shown.f.reset_why, C_DIM, 5);
    } else if (shown.page == P_RESET) {
        y += pitch * screen_label_words(to, l.m, y, text_w, pitch, small,
                                        "ERASES the WiFi networks, the time zone, the panel's name and its pairings.",
                                        C_TEXT, 4);
        screen_label_words(to, l.m, y + pitch / 2, text_w, pitch, small,
                           "The books stay on the card. The panel starts as a new one.", C_DIM, 3);
    } else if (shown.page == P_FORMAT && shown.offered && !shown.f.format_why[0]) {
        y += pitch * screen_label_words(to, l.m, y, text_w, pitch, small, "This card cannot be used as it is.",
                                        C_TEXT, 2);
        y += pitch * screen_label_words(to, l.m, y, text_w, pitch, small, shown.f.card, C_DIM, 2);
        screen_label_words(to, l.m, y + pitch / 2, text_w, pitch, small,
                           "\"Format\" makes it ready for books and ERASES EVERYTHING on it.", C_TEXT, 4);
    } else if (shown.page == P_FORMAT) {
        y += pitch * screen_label_words(to, l.m, y, text_w, pitch, small, shown.f.card, C_TEXT, 3);
        if (shown.f.format_why[0])
            screen_label_words(to, l.m, y + pitch / 2, text_w, pitch, small, shown.f.format_why, C_DIM, 4);
        else
            screen_label_words(to, l.m, y + pitch / 2, text_w, pitch, small,
                               "ERASES EVERYTHING on the card and makes it FAT32, which Windows does not offer "
                               "for a large one.", C_DIM, 5);
    } else {
        paint_rows(to, &l);
    }
    paint_foot(to, &l, T_BACK, asks(&shown) ? "Cancel" : "Back", C_BUTTON);
    paint_foot(to, &l, T_DO, shown.page == P_FORMAT ? "Format" : "Reset", C_DANGER);
    paint_foot(to, &l, T_MORE, "More", C_BUTTON);
}

/* ---- core 0 ------------------------------------------------------------------ */

/* Draws it again where it changed; not yet when the one before is being drawn. */
static void show(void) {
    if (!redraw && memcmp(&now, &shown, sizeof now) == 0)
        return;
    if (!screen_ready())
        return;
    lay_t l;
    layout(&l);
    int y0 = l.h, y1 = 0;
    /* all of it: another page, or a page of the facts and they changed */
    bool all = redraw || now.page != shown.page || now.offered != shown.offered || now.first != shown.first || now.dev != shown.dev ||
               now.more != shown.more ||
               (now.page == P_ABOUT && memcmp(now.f.about, shown.f.about, sizeof now.f.about) != 0) ||
               (now.page == P_RESET && strcmp(now.f.reset_why, shown.f.reset_why) != 0) ||
               (now.page == P_FORMAT && (strcmp(now.f.card, shown.f.card) != 0 ||
                                         strcmp(now.f.format_why, shown.f.format_why) != 0));
    /* else what is touched, what was, and the row of what was set */
    const int things[4] = {now.hit != shown.hit ? now.hit : T_NONE, now.hit != shown.hit ? shown.hit : T_NONE,
                           now.f.bright != shown.f.bright ? T_PLUS : T_NONE,
                           now.f.blank != shown.f.blank || now.f.blank_least != shown.f.blank_least ||
                           now.f.blank_most != shown.f.blank_most ? T_LATER : T_NONE};
    for (int i = 0; i < 4 && !all; i++) {
        box_t b = place_of(&l, &now, things[i]);
        if (things[i] == T_SECRET)
            continue;                    /* the hidden place: nothing shows that it is touched */
        if (b.w > 0 && b.y < y0)
            y0 = b.y;
        if (b.w > 0 && b.y + b.h > y1)
            y1 = b.y + b.h;
    }
    memcpy(&shown, &now, sizeof shown);
    redraw = false;
    if (all)
        screen_paint(paint, 0, l.h);
    else if (y0 < y1)
        screen_paint(paint, y0, y1);     /* (nothing of this page changed: no picture) */
}

/* Where the facts go (menu.h). */
menu_facts_t *menu_facts(void) {
    return &now.f;
}

/* Developer mode (menu.h). */
bool menu_developer(void) {
    return now.dev;
}

/* The license touched (menu.h). */
int menu_license(void) {
    return picked;
}

/* Puts it on (menu.h). */
void menu_open(void) {
    now.page = P_SETTINGS;
    now.offered = false;
    now.first = 0;
    now.hit = T_NONE;
    taps = 0;
    was_down = false;
    redraw = true;
}

/* "Format Card" by itself (menu.h). */
void menu_open_format(void) {
    covered = now;
    menu_open();
    now.page = P_FORMAT;
    now.offered = true;
}

/* It goes (menu.h). */
void menu_close_format(void) {
    if (now.offered)
        now = covered;
    menu_redraw();
}

/* Drawn whole again (menu.h). */
void menu_redraw(void) {
    redraw = true;
    was_down = false;
    now.hit = T_NONE;
}

/* Each time round (menu.h). */
menu_want_t menu_step(bool down, int x, int y) {
    menu_want_t want = MENU_NOTHING;
    uint32_t ms = to_ms_since_boot(get_absolute_time());
    /* a thing is what the finger came down on, nothing once it has left it, and
       counts when it is let go there */
    int at = down ? thing_at(x, y) : T_NONE;
    if (taps > 0 && (ms - tap_ms > SECRET_MS || now.page != P_ABOUT))
        taps = 0;                        /* the hidden place's count: over when it was left too long */
    if (down && !was_down) {
        now.hit = at;
        if (at != T_SECRET)
            taps = 0;                    /* ... or anything else was touched between */
    } else if (down && at != now.hit) {
        now.hit = T_NONE;
    } else if (!down && was_down && now.hit != T_NONE) {
        int what = now.hit, i = what >= T_ITEM ? item_of(now.page, now.first + what - T_ITEM) : -1, page = now.page;
        now.hit = T_NONE;
        if (what == T_BACK && (now.page == P_SETTINGS || now.offered))
            want = MENU_BACK;
        else if (what == T_BACK)
            now.page = pages[now.page].back;
        else if (what == T_MORE)
            now.first = item_of(now.page, now.first + ROWS) >= 0 ? now.first + ROWS : 0;
        else if (what == T_SECRET) {
            taps++;
            tap_ms = ms;
            printf("settings: About touched, %d of %d\n", taps, SECRET_TAPS);   /* (106: so /log shows it counts) */
            if (taps >= SECRET_TAPS) {
                now.dev = !now.dev;
                taps = 0;
                printf("settings: developer mode %s - About touched %d times\n", now.dev ? "on" : "off", SECRET_TAPS);
            }
        }
        else if (what == T_DO) {
            want = page == P_FORMAT ? MENU_FORMAT : MENU_FACTORY;
                                         /* asked and answered: "Device" is what stands when the count is
                                            cancelled - not this question, "Reset" under where "Cancel" was */
            now.page = pages[now.page].back;
        }
        else if (what == T_MINUS)
            want = MENU_DIMMER;
        else if (what == T_PLUS)
            want = MENU_BRIGHTER;
        else if (what == T_SOONER)
            want = MENU_SOONER;
        else if (what == T_LATER)
            want = MENU_LATER;
        else if (i >= 0 && kind_of(i) == K_PAGE)
            now.page = does_of(i);
        else if (i >= 0) {
            want = (menu_want_t)does_of(i);
            if (i >= ITEMS)
                picked = i - ITEMS;      /* a license: home.c asks which (menu_license) */
        }
        if (now.page != page)
            now.first = 0;               /* another page: from its first thing */
    }
    was_down = down;
    now.more = taps >= SECRET_HINT ? SECRET_TAPS - taps : 0;
    if (want == MENU_NOTHING || want == MENU_DIMMER || want == MENU_BRIGHTER || want == MENU_SOONER ||
        want == MENU_LATER)
        show();                          /* it stays: its picture kept up */
    return want;
}
