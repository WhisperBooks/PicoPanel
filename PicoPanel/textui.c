/* textui.c - a page of text to scroll through (textui.h). NOT product code. */

#include <stdio.h>
#include <string.h>

#include "pico/stdlib.h"

#include "screen.h"
#include "textui.h"

/* Colours: wifiui.c's. */
#define C_BACK 0x101D38
/* The rule, the bar's ground. */
#define C_ROW 0x1D2C50
/* What is touched; an arrow that leads nowhere. */
#define C_TOUCHED 0x3B5290
/* A button. */
#define C_BUTTON 0x2B3D6B
/* The text. */
#define C_TEXT 0xF7EFDD
/* The bar. */
#define C_DIM 0x9FB0D0
/* The title. */
#define C_TITLE 0xFFBE28

/* Bytes of a line as it is drawn, its closing NUL included: more than either
   screen has room for letters. */
#define LINE_LEN 96
/* An arrow held this long goes on by itself, in ms ... */
#define HOLD_MS 500u
/* ... a screen each this long, in ms. */
#define AGAIN_MS 180u

/* What may be touched. */
enum {
    /* Nothing. */
    T_NONE = 0,
    /* "Back". */
    T_BACK,
    /* The text towards its top ... */
    T_UP,
    /* ... and its end. */
    T_DOWN,
    /* The text itself: it goes with the finger. */
    T_TEXT
};

/* A place in the text: a line's beginning. */
typedef struct {
    /* The piece (the page's n: past the last line). */
    int part;
    /* The byte in it. */
    uint32_t at;
} pos_t;

/* What the picture is made from. */
typedef struct {
    /* The title. */
    const char *title;
    /* The pieces, and how many. */
    textui_part_t parts[TEXTUI_PARTS];
    /* As said. */
    int n;
    /* The first line on the screen. */
    pos_t top;
    /* A line stands under the last on the screen: it can go on. */
    bool more;
    /* What is touched (T_). */
    int hit;
} text_t;

/* What is to be shown, and what the picture shows: core 1 reads the second,
   changed only while screen_ready(). */
static text_t now, shown;
/* All of the picture is to be drawn. */
static bool redraw;
/* It was touched at the last look. */
static bool was_down;
/* The finger came down on the text: where it was when the text last went. */
static int drag_y;
/* When the finger came down, and when a held arrow last went on, in ms. */
static uint32_t down_ms, again_ms;
/* A held arrow has gone on by itself: letting it go does nothing more. */
static bool held;

/* A box. */
typedef struct {
    /* Its left top corner, its size. */
    int x, y, w, h;
} box_t;

/* Where things are, by the picture's size: the Presto's 240 x 240 (the main
   panel), the ResTouch's 480 x 320. library.c's page. */
typedef struct {
    /* The picture is the wide one. */
    bool big;
    /* The picture's size, the margin at its sides. */
    int w, h, m;
    /* The line the title stands on, and the rule under it. */
    int head, rule;
    /* The line the first line of text stands on, how far the next is, how many
       there are, how wide one may be. */
    int line, pitch, rows, text_w;
    /* The bar at the right: its left edge, its top, its height. */
    int bar_x, bar_y, bar_h;
    /* The foot's buttons: their top and height. */
    int foot, foot_h;
} lay_t;

/* Works the places out. */
static void layout(lay_t *l) {
    screen_grab_size(&l->w, &l->h);
    l->big = l->w >= 480;
    l->m = l->big ? 12 : 8;
    l->head = l->big ? 32 : 22;
    l->rule = l->big ? 42 : 30;
    l->foot_h = l->big ? 52 : 40;
    l->foot = l->h - l->foot_h - (l->big ? 4 : 6);
    l->pitch = l->big ? 22 : 16;
    l->line = l->rule + (l->big ? 24 : 18);
    l->rows = (l->foot - (l->big ? 8 : 6) - l->line) / l->pitch + 1;   /* the last one's tails over the foot */
    l->bar_x = l->w - (l->big ? 8 : 5);
    l->bar_y = l->rule + (l->big ? 8 : 6);
    l->bar_h = l->foot - (l->big ? 8 : 6) - l->bar_y;
    l->text_w = l->bar_x - (l->big ? 8 : 5) - l->m;
}

/* The font the text is in. */
static const screen_font_t *font_of(const lay_t *l) {
    return l->big ? FONT_16 : FONT_12;
}

/* Where a thing is: three at the foot, "Back" first (library.c's), and the
   text between the rule and them. */
static box_t place_of(const lay_t *l, int what) {
    int gap = l->big ? 12 : 6, slot = (l->w - 2 * l->m - 2 * gap) / 3;
    if (what >= T_BACK && what <= T_DOWN)
        return (box_t){l->m + (what - T_BACK) * (slot + gap), l->foot, slot, l->foot_h};
    if (what == T_TEXT)
        return (box_t){0, l->rule, l->w, l->foot - l->rule};
    return (box_t){0, 0, 0, 0};
}

/* What is at x, y (T_). */
static int thing_at(int x, int y) {
    lay_t l;
    layout(&l);
    for (int t = T_BACK; t <= T_TEXT; t++) {
        box_t b = place_of(&l, t);
        if (b.w > 0 && x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h)
            return t;
    }
    return T_NONE;
}

/* ---- the lines (either core: they only read) -------------------------------- */

/* How far the letter after c is, in sixteenths of a pixel (screen.h: a font's
   letters are four signs, then the characters 32 to 126). */
static int advance_of(const screen_font_t *font, char c) {
    return font->glyphs[(unsigned char)c - 32 + 4].advance;
}

/* THE LINE OF A PIECE THAT BEGINS AT `at` (under its len): as the font writes it
   into out (LINE_LEN bytes; NULL: not wanted), w pixels wide at the most; where
   the next begins is answered - past `at` always, the piece's len after its last.
   It ends at the text's own line end, or where the next word has no room - at
   the last blank after a word, or in a word wider than a line. */
static uint32_t line_end(const textui_part_t *p, uint32_t at, int w, const screen_font_t *font, char *out) {
    int n = 0, sum = 0, blank_n = 0;
    uint32_t i = at, blank_i = 0;
    bool ink = false, blank = false;     /* a letter was written; a blank after one can be broken at */
    for (; i < p->len; i++) {
        unsigned char c = (unsigned char)p->text[i];
        char g;
        if (c == '\n') {
            i++;
            break;
        }
        if (c == '\t')
            g = ' ';
        else if (c >= 0xC0)
            g = '?';                     /* a letter the font has not: its first byte ... */
        else if (c >= 0x80 || c < 32 || c == 127)
            continue;                    /* ... its others; and what is no letter at all */
        else
            g = (char)c;
        int a = advance_of(font, g);
        if (n > 0 && ((sum + a + 8) / 16 > w || n + 1 >= LINE_LEN)) {
            if (g != ' ' && blank) {     /* back to the last blank: the word begun goes to the next line */
                n = blank_n;
                i = blank_i;
            }
            while (i < p->len && p->text[i] == ' ')
                i++;                     /* the next line begins with a word ... */
            if (i < p->len && p->text[i] == '\n')
                i++;                     /* ... and is not an empty one for blanks at this one's end */
            break;
        }
        if (g == ' ' && ink) {
            blank = true;
            blank_n = n;
            blank_i = i;
        }
        ink = ink || g != ' ';
        if (out)
            out[n] = g;
        n++;
        sum += a;
    }
    if (out)
        out[n] = '\0';
    return i;
}

/* The first line of piece `part` or, when that has none, of the next that has
   one; t's n when there is none. */
static pos_t first_from(const text_t *t, int part) {
    while (part < t->n && t->parts[part].len == 0)
        part++;
    return (pos_t){part < t->n ? part : t->n, 0};
}

/* The line after the one at p; t's n for its piece when p is the last. */
static pos_t line_after(const text_t *t, pos_t p, const lay_t *l) {
    if (p.part >= t->n)
        return p;
    uint32_t e = line_end(&t->parts[p.part], p.at, l->text_w, font_of(l), NULL);
    return e < t->parts[p.part].len ? (pos_t){p.part, e} : first_from(t, p.part + 1);
}

/* The line before the one at p (or the last of all, for the place past it);
   false when p is the first. A line's beginning is found from the beginning of
   the text's own line it is of: nothing is kept of the lines gone by. */
static bool line_before(const text_t *t, pos_t *p, const lay_t *l) {
    int part = p->part;
    uint32_t to = p->at;                 /* the line wanted ends here */
    if (part >= t->n || to == 0) {       /* the last line of the piece before that has one */
        do {
            if (--part < 0)
                return false;
        } while (t->parts[part].len == 0);
        to = t->parts[part].len;
    }
    const textui_part_t *q = &t->parts[part];
    uint32_t s = to - 1;                 /* in the text's line that ends before `to` - its line end, when at one */
    while (s > 0 && q->text[s - 1] != '\n')
        s--;
    for (;;) {
        uint32_t e = line_end(q, s, l->text_w, font_of(l), NULL);
        if (e >= to)
            break;
        s = e;
    }
    *p = (pos_t){part, s};
    return true;
}

/* Whether a line stands under the last of the screen, as now.top is. */
static bool more_below(const lay_t *l) {
    pos_t p = now.top;
    for (int i = 0; i < l->rows && p.part < now.n; i++)
        p = line_after(&now, p, l);
    return p.part < now.n;
}

/* The text by lines: on (lines > 0) or back; never past its ends. True when it
   went at all. */
static bool scroll(int lines) {
    lay_t l;
    layout(&l);
    bool went = false;
    for (; lines > 0 && now.more; lines--) {
        now.top = line_after(&now, now.top, &l);
        now.more = more_below(&l);
        went = true;
    }
    for (; lines < 0 && line_before(&now, &now.top, &l); lines++)
        went = true;
    if (went)
        now.more = more_below(&l);
    return went;
}

/* ---- the picture (core 1) --------------------------------------------------- */

/* A button's ground, lit when it is what is touched. */
static box_t paint_ground(const screen_canvas_t *to, const lay_t *l, int what) {
    box_t b = place_of(l, what);
    screen_round(to, b.x, b.y, b.w, b.h, l->big ? 6 : 4, shown.hit == what ? C_TOUCHED : C_BUTTON);
    return b;
}

/* An arrow's button (library.c's): faint when the text is at that end. */
static void paint_arrow(const screen_canvas_t *to, const lay_t *l, int what, bool faint) {
    box_t b = paint_ground(to, l, what);
    int u = l->big ? 2 : 1, half = 10, cx = b.x + b.w / 2, cy = b.y + b.h / 2;
    for (int i = 0; i <= half; i++) {
        int y = what == T_UP ? cy - half / 2 * u + i * u - u : cy + half / 2 * u - i * u;
        screen_box(to, cx - i * u, y, (2 * i + 1) * u, u, faint ? C_TOUCHED : C_TEXT);
    }
}

/* Bytes of the text before the line at p. */
static uint32_t bytes_to(const text_t *t, pos_t p) {
    uint32_t sum = p.part < t->n ? p.at : 0;
    for (int i = 0; i < p.part && i < t->n; i++)
        sum += t->parts[i].len;
    return sum;
}

/* The picture (screen_paint_fn). */
static void paint(const screen_canvas_t *to) {
    const text_t *t = &shown;
    lay_t l;
    layout(&l);
    char line[LINE_LEN];
    screen_box(to, 0, 0, l.w, l.h, C_BACK);
    screen_label_cut(to, l.m, l.head, l.w - 2 * l.m, l.big ? FONT_24 : FONT_16, t->title ? t->title : "", C_TITLE);
    screen_box(to, l.m, l.rule, l.w - 2 * l.m, l.big ? 2 : 1, C_ROW);
    /* the lines */
    pos_t p = t->top;
    for (int i = 0; i < l.rows && p.part < t->n; i++) {
        uint32_t e = line_end(&t->parts[p.part], p.at, l.text_w, font_of(&l), line);
        screen_label(to, l.m, l.line + i * l.pitch, font_of(&l), line, C_TEXT);
        p = e < t->parts[p.part].len ? (pos_t){p.part, e} : first_from(t, p.part + 1);
    }
    /* where it stands: the part of the bar that is what the screen has of the
       text - none when it has all of it */
    uint32_t all = bytes_to(t, (pos_t){t->n, 0}), from = bytes_to(t, t->top), upto = bytes_to(t, p);
    if (all > 0 && (from > 0 || upto < all)) {
        int bw = l.big ? 4 : 3, y0 = (int)((uint64_t)from * (uint32_t)l.bar_h / all),
            y1 = (int)((uint64_t)upto * (uint32_t)l.bar_h / all), least = l.big ? 12 : 8;
        if (y1 - y0 < least) {           /* a long text: still something to see */
            y0 = y0 + least > l.bar_h ? l.bar_h - least : y0;
            y1 = y0 + least;
        }
        screen_box(to, l.bar_x, l.bar_y, bw, l.bar_h, C_ROW);
        screen_box(to, l.bar_x, l.bar_y + y0, bw, y1 - y0, C_DIM);
    }
    box_t back = paint_ground(to, &l, T_BACK);
    screen_label_mid(to, back.x + back.w / 2, back.y + back.h / 2, l.big ? FONT_16 : FONT_12, "Back", C_TEXT);
    paint_arrow(to, &l, T_UP, t->top.part == first_from(t, 0).part && t->top.at == 0);
    paint_arrow(to, &l, T_DOWN, !t->more);
}

/* ---- core 0 ------------------------------------------------------------------ */

/* Draws it again where it changed; not yet when the one before is being drawn:
   the foot for what is touched, the text and the foot when it went. */
static void show(void) {
    if (!redraw && memcmp(&now, &shown, sizeof now) == 0)
        return;
    if (!screen_ready())
        return;
    lay_t l;
    layout(&l);
    bool went = now.top.part != shown.top.part || now.top.at != shown.top.at || now.more != shown.more;
    bool all = redraw || now.title != shown.title || now.n != shown.n ||
               memcmp(now.parts, shown.parts, sizeof now.parts) != 0;
    memcpy(&shown, &now, sizeof shown);
    redraw = false;
    screen_paint(paint, all ? 0 : went ? l.rule : l.foot, all || went ? l.h : l.foot + l.foot_h);
}

/* Puts it on (textui.h). */
void textui_open(const char *title, const textui_part_t *parts, int n) {
    lay_t l;
    layout(&l);
    memset(&now, 0, sizeof now);
    now.title = title;
    now.n = n < 0 ? 0 : n > TEXTUI_PARTS ? TEXTUI_PARTS : n;
    for (int i = 0; i < now.n; i++)
        now.parts[i] = parts[i];
    now.top = first_from(&now, 0);
    now.more = more_below(&l);
    was_down = false;
    redraw = true;
}

/* Drawn whole again (textui.h). */
void textui_redraw(void) {
    redraw = true;
    was_down = false;
    now.hit = T_NONE;
}

/* Each time round (textui.h). */
bool textui_step(bool down, int x, int y) {
    lay_t l;
    layout(&l);
    uint32_t ms = to_ms_since_boot(get_absolute_time());
    int at = down ? thing_at(x, y) : T_NONE;
    bool stays = true;
    if (down && !was_down) {
        now.hit = at;
        drag_y = y;
        down_ms = again_ms = ms;
        held = false;
    } else if (down && now.hit == T_TEXT) {
        /* the text goes with the finger, a line for each line's height */
        while (y - drag_y >= l.pitch && scroll(-1))
            drag_y += l.pitch;
        while (drag_y - y >= l.pitch && scroll(1))
            drag_y -= l.pitch;
        if (y - drag_y >= l.pitch || drag_y - y >= l.pitch)
            drag_y = y;                  /* at an end: it does not owe the way back */
    } else if (down && at != now.hit) {
        now.hit = T_NONE;                /* slid off a button: it is not touched any more */
    } else if (down && (now.hit == T_UP || now.hit == T_DOWN)) {
        /* an arrow held goes on, a screen at a time */
        if (ms - down_ms >= HOLD_MS && ms - again_ms >= AGAIN_MS) {
            scroll(now.hit == T_UP ? -(l.rows - 1) : l.rows - 1);
            again_ms = ms;
            held = true;
        }
    } else if (!down && was_down && now.hit != T_NONE) {
        int what = now.hit;
        now.hit = T_NONE;
        if (what == T_BACK)
            stays = false;
        else if (what == T_UP && !held)
            scroll(-(l.rows - 1));
        else if (what == T_DOWN && !held)
            scroll(l.rows - 1);
    }
    was_down = down;
    if (stays)
        show();
    return stays;
}
