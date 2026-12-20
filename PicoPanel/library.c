/* library.c - the card's books on the panel (library.h). NOT product code. */

#include <stdio.h>
#include <string.h>

#include "pico/stdlib.h"

#include "card.h"
#include "catalog.h"
#include "library.h"
#include "screen.h"
#include "sqlport.h"

/* Colours: wifiui.c's. */
#define C_BACK 0x101D38
/* The rule, a row that says something. */
#define C_ROW 0x1D2C50
/* What is touched. */
#define C_TOUCHED 0x3B5290
/* A button, a book's row. */
#define C_BUTTON 0x2B3D6B
/* The text. */
#define C_TEXT 0xF7EFDD
/* Text that matters less. */
#define C_DIM 0x9FB0D0
/* The title. */
#define C_TITLE 0xFFBE28

/* Books on the screen at once. */
#define SHOWN 5
/* A book's name in its row: its bytes (cut to the row's width when drawn). */
#define NAME_LEN 64
/* A book's name on its own page: its bytes. */
#define WHOLE_LEN 120

/* What is on. */
enum {
    /* The list. */
    V_LIST = 0,
    /* A book's page. */
    V_BOOK,
    /* Words: no card, no books, the catalogue not read. */
    V_SAID
};

/* What may be touched. */
enum {
    /* Nothing. */
    T_NONE = 0,
    /* "Back". */
    T_BACK,
    /* The list towards its top ... */
    T_UP,
    /* ... and its end. */
    T_DOWN,
    /* A book: T_ROW + its row. */
    T_ROW
};

/* What the picture is made from. */
typedef struct {
    /* What is on (V_). */
    int view;
    /* What is touched (T_). */
    int hit;
    /* The books in all, the first row's place among them, the rows there are. */
    int count, top, n;
    /* The rows' names. */
    char name[SHOWN][NAME_LEN];
    /* V_BOOK: its name whole, what it is, its size, when it was changed, where
       it is. */
    char whole[WHOLE_LEN];
    /* As said. */
    char kind[24], size[24], changed[20], where[64];
    /* V_SAID: the words. */
    char said[64];
} lib_t;

/* What is to be shown, and what the picture shows: core 1 reads the second,
   changed only while screen_ready(). */
static lib_t now, shown;
/* The rows' books, as the catalogue gave them: core 0's alone - 1.8 KB, in
   PSRAM where the catalogue's own memory is (sqlport.h): the Presto's C heap
   is short. Written before they are read (from_top). */
#if SQL_PSRAM && defined(__arm__)
static card_book_t rows[SHOWN] __attribute__((section(".psram_uninitialised.library")));
#else
static card_book_t rows[SHOWN];
#endif
/* All of the picture is to be drawn. */
static bool redraw;
/* It was touched at the last look. */
static bool was_down;
/* The finger came down on a book and has not left the panel: the list goes
   with it. Where it was when the list last went, and that it has gone. */
static bool drag;
/* As said. */
static int drag_y;
/* As said: the book under it is then not opened. */
static bool dragged;
/* When the catalogue was last looked at for other books, in ms. */
static uint32_t looked_ms;
/* It is looked at this often, in ms. */
#define LOOK_MS 500u

/* A box. */
typedef struct {
    /* Its left top corner, its size. */
    int x, y, w, h;
} box_t;

/* Where things are, by the picture's size: the Presto's 240 x 240 (the main
   panel), the ResTouch's 480 x 320. pairui.c's list. */
typedef struct {
    /* The picture is the wide one. */
    bool big;
    /* The picture's size, the margin at its sides. */
    int w, h, m;
    /* The line the title stands on, and the rule under it. */
    int head, rule;
    /* The first row's top, a row's height, how far the next is. */
    int row, row_h, row_pitch;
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
    l->row = l->big ? 50 : 36;
    l->row_h = l->big ? 38 : 28;
    l->row_pitch = l->big ? 42 : 31;
    l->foot_h = l->big ? 52 : 40;
    l->foot = l->h - l->foot_h - (l->big ? 4 : 6);
}

/* Where a thing of m's view is: nothing (no width) when it is not there. */
static box_t place_of(const lay_t *l, const lib_t *m, int what) {
    int gap = l->big ? 12 : 6, slot = (l->w - 2 * l->m - 2 * gap) / 3;
    if (what == T_BACK && m->view != V_LIST)
        return (box_t){l->m, l->foot, l->w - 2 * l->m, l->foot_h};
    if (m->view != V_LIST)
        return (box_t){0, 0, 0, 0};
    if (what == T_BACK || what == T_UP || what == T_DOWN)   /* three at the foot, "Back" first */
        return (box_t){l->m + (what - T_BACK) * (slot + gap), l->foot, slot, l->foot_h};
    if (what >= T_ROW && what < T_ROW + m->n)
        return (box_t){l->m, l->row + (what - T_ROW) * l->row_pitch, l->w - 2 * l->m, l->row_h};
    return (box_t){0, 0, 0, 0};
}

/* What is at x, y (T_). */
static int thing_at(int x, int y) {
    lay_t l;
    layout(&l);
    for (int t = T_BACK; t < T_ROW + SHOWN; t++) {
        box_t b = place_of(&l, &now, t);
        if (b.w > 0 && x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h)
            return t;
    }
    return T_NONE;
}

/* ---- the picture (core 1) --------------------------------------------------- */

/* A button's ground, lit when it is what is touched. */
static box_t paint_ground(const screen_canvas_t *to, const lay_t *l, int what) {
    box_t b = place_of(l, &shown, what);
    if (b.w > 0)
        screen_round(to, b.x, b.y, b.w, b.h, l->big ? 6 : 4, shown.hit == what ? C_TOUCHED : C_BUTTON);
    return b;
}

/* An arrow's button: its head drawn of lines, pointing up or down; faint when
   the list is at that end. */
static void paint_arrow(const screen_canvas_t *to, const lay_t *l, int what, bool faint) {
    box_t b = paint_ground(to, l, what);
    int u = l->big ? 2 : 1, half = 10, cx = b.x + b.w / 2, cy = b.y + b.h / 2;
    for (int i = 0; i <= half && b.w > 0; i++) {
        int y = what == T_UP ? cy - half / 2 * u + i * u - u : cy + half / 2 * u - i * u;
        screen_box(to, cx - i * u, y, (2 * i + 1) * u, u, faint ? C_TOUCHED : C_TEXT);
    }
}

/* A line of a book's page: what it is of, and what it is. */
static void paint_fact(const screen_canvas_t *to, const lay_t *l, int y, const char *of, const char *is) {
    const screen_font_t *small = l->big ? FONT_16 : FONT_12;
    int at = l->m + (l->big ? 110 : 66);
    screen_label(to, l->m, y, small, of, C_DIM);
    screen_label_cut(to, at, y, l->w - l->m - at, small, is, C_TEXT);
}

/* The picture (screen_paint_fn). */
static void paint(const screen_canvas_t *to) {
    lay_t l;
    layout(&l);
    const screen_font_t *large = l.big ? FONT_24 : FONT_16, *small = l.big ? FONT_16 : FONT_12;
    int pitch = l.big ? 28 : 20, text_w = l.w - 2 * l.m, y = l.row + (l.big ? 18 : 14);
    char text[32];
    screen_box(to, 0, 0, l.w, l.h, C_BACK);
    screen_label(to, l.m, l.head, large, shown.view == V_BOOK ? "Book" : "Library", C_TITLE);
    screen_box(to, l.m, l.rule, l.w - 2 * l.m, l.big ? 2 : 1, C_ROW);
    if (shown.view == V_SAID) {
        screen_label_words(to, l.m, y, text_w, pitch, small, shown.said, C_TEXT, 4);
    } else if (shown.view == V_BOOK) {
        y += pitch * screen_label_words(to, l.m, y, text_w, pitch, small, shown.whole, C_TEXT, 3) + pitch / 3;
        paint_fact(to, &l, y, "Kind", shown.kind);
        paint_fact(to, &l, y + pitch, "Size", shown.size);
        paint_fact(to, &l, y + 2 * pitch, "Changed", shown.changed);
        paint_fact(to, &l, y + 3 * pitch, "Folder", shown.where);
    } else {
        /* where the list stands, at the title's right */
        if (shown.count == 1)
            snprintf(text, sizeof text, "1 book");
        else if (shown.count <= SHOWN)
            snprintf(text, sizeof text, "%d books", shown.count);
        else
            snprintf(text, sizeof text, "%d-%d of %d", shown.top + 1, shown.top + shown.n, shown.count);
        screen_label(to, l.w - l.m - screen_label_width(small, text), l.head, small, text, C_DIM);
        for (int i = 0; i < shown.n; i++) {
            box_t b = paint_ground(to, &l, T_ROW + i);
            screen_label_cut(to, b.x + l.m, b.y + b.h / 2 + (l.big ? 6 : 4), b.w - 2 * l.m, small, shown.name[i],
                             C_TEXT);
        }
        paint_arrow(to, &l, T_UP, shown.top <= 0);
        paint_arrow(to, &l, T_DOWN, shown.top + shown.n >= shown.count);
    }
    box_t back = paint_ground(to, &l, T_BACK);
    screen_label_mid(to, back.x + back.w / 2, back.y + back.h / 2, small, "Back", C_TEXT);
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
    int y0 = l.h, y1 = 0, hit = now.hit, was = shown.hit;
    /* only what is touched changed: its rows, and those of what was */
    shown.hit = now.hit;
    bool only_hit = !redraw && memcmp(&now, &shown, sizeof now) == 0;
    shown.hit = was;
    const int things[2] = {hit, was};
    for (int i = 0; i < 2 && only_hit; i++) {
        box_t b = place_of(&l, &now, things[i]);
        if (b.w > 0 && b.y < y0)
            y0 = b.y;
        if (b.w > 0 && b.y + b.h > y1)
            y1 = b.y + b.h;
    }
    if (!only_hit || y0 >= y1) {
        y0 = 0;
        y1 = l.h;
    }
    memcpy(&shown, &now, sizeof shown);
    redraw = false;
    screen_paint(paint, y0, y1);
}

/* A book's name as its row shows it: its file's, without the end that says what
   it is, a '_' as a blank. */
static void name_of(const char *path, char *out, size_t cap) {
    const char *file = strrchr(path, '/'), *end;
    file = file ? file + 1 : path;
    end = strrchr(file, '.');
    if (!end || end == file)
        end = file + strlen(file);
    snprintf(out, cap, "%.*s", (int)(end - file), file);
    for (char *c = out; *c; c++)
        if (*c == '_')
            *c = ' ';
}

/* The rows' names from their books. */
static void names(void) {
    memset(now.name, 0, sizeof now.name);
    for (int i = 0; i < now.n; i++)
        name_of(rows[i].path, now.name[i], sizeof now.name[i]);
}

/* Words in place of the list. */
static void say(const char *words) {
    memset(&now, 0, sizeof now);
    now.view = V_SAID;
    snprintf(now.said, sizeof now.said, "%s", words);
}

/* The list from its top, as the catalogue has it now - or why there is none. */
static void from_top(void) {
    int count = catalog_ready() ? catalog_count() : -1;
    int got = count > 0 ? catalog_sorted("", true, rows, count < SHOWN ? count : SHOWN) : 0;
    drag = false;
    if (count < 0 || got < 0) {
        say(catalog_scanning() ? "The card's list of books is being made."
                               : "No card, or its list of books cannot be read.");
        return;
    }
    if (count == 0 || got == 0) {
        say(catalog_scanning() ? "The card is being looked through. No books yet." : "No books on the card.");
        return;
    }
    memset(&now, 0, sizeof now);
    now.view = V_LIST;
    now.count = count;
    now.n = got;
    names();
}

/* The list by rows: by > 0 towards its end, by < 0 towards its top - as far as
   it goes. The rows that stay are moved, those that come are asked for; when
   not as many came as the count promised, the catalogue changed under it: from
   the top again. */
static void scroll(int by) {
    if (now.view != V_LIST || now.n < SHOWN)
        return;
    if (by > now.count - now.top - now.n)
        by = now.count - now.top - now.n;
    if (by < -now.top)
        by = -now.top;
    if (by == 0)
        return;
    int k = by > 0 ? by : -by, got;
    if (k > SHOWN - 1)                   /* one row stays at least: the others are asked for from it */
        k = SHOWN - 1;
    if (by > 0) {
        memmove(&rows[0], &rows[k], (size_t)(SHOWN - k) * sizeof rows[0]);
        got = catalog_sorted(rows[SHOWN - k - 1].path, true, &rows[SHOWN - k], k);
    } else {
        memmove(&rows[k], &rows[0], (size_t)(SHOWN - k) * sizeof rows[0]);
        got = catalog_sorted(rows[k].path, false, rows, k);
    }
    if (got != k) {
        printf("library: %d of %d books came - its list from the top again\n", got, k);
        from_top();
        return;
    }
    now.top += by > 0 ? k : -k;
    names();
}

/* A row's book on its own page. */
static void open_book(int row) {
    const card_book_t *b = &rows[row];
    const char *file = strrchr(b->path, '/'), *type = catalog_type(b->path), *end = strrchr(b->path, '.');
    char ends[8] = "";
    file = file ? file + 1 : b->path;
    for (size_t i = 0; end && end[i + 1] && i < sizeof ends - 1; i++)
        ends[i] = (char)(end[i + 1] >= 'a' && end[i + 1] <= 'z' ? end[i + 1] - 32 : end[i + 1]);
    now.view = V_BOOK;
    now.hit = T_NONE;
    name_of(b->path, now.whole, sizeof now.whole);
    snprintf(now.kind, sizeof now.kind, "%s (%s)", type && strstr(type, "epub") ? "Book" : "Audiobook", ends);
    if (b->size >= 10u * 1024u * 1024u)
        snprintf(now.size, sizeof now.size, "%lu MB", (unsigned long)(b->size >> 20));
    else if (b->size >= 1024u * 1024u)
        snprintf(now.size, sizeof now.size, "%lu.%lu MB", (unsigned long)(b->size >> 20),
                 (unsigned long)((b->size & 0xFFFFFu) * 10u >> 20));
    else
        snprintf(now.size, sizeof now.size, "%lu KB", (unsigned long)((b->size + 1023u) >> 10));
    snprintf(now.changed, sizeof now.changed, "%.10s %.5s", b->modified, b->modified + 11);   /* "2026-12-16 10:00" */
    if (file - b->path <= 1)
        snprintf(now.where, sizeof now.where, "root");   /* "the card's top" in 103: the owner 21:08 */
    else
        snprintf(now.where, sizeof now.where, "%.*s", (int)(file - b->path - 1) > 62 ? 62 : (int)(file - b->path - 1),
                 b->path);
}

/* Puts it on (library.h). */
void library_open(void) {
    was_down = false;
    redraw = true;
    looked_ms = to_ms_since_boot(get_absolute_time());
    from_top();
}

/* Drawn whole again (library.h). */
void library_redraw(void) {
    redraw = true;
    was_down = false;
    drag = false;
    now.hit = T_NONE;
}

/* Each time round (library.h). */
bool library_step(bool down, int x, int y) {
    lay_t l;
    layout(&l);
    /* the card's books are other ones (a scan found some, the card went): the
       list from its top; a book's page stays, it is what was read */
    uint32_t ms = to_ms_since_boot(get_absolute_time());
    if (ms - looked_ms >= LOOK_MS) {
        bool is = catalog_ready() && catalog_count() > 0;
        looked_ms = ms;
        if (now.view == V_SAID ? is : now.view == V_LIST && (!is || catalog_count() != now.count)) {
            from_top();
            redraw = true;
        }
    }
    /* a thing is what the finger came down on, nothing once it has left it, and
       counts when it is let go there; A BOOK'S ROW takes the list with it */
    int at = down ? thing_at(x, y) : T_NONE;
    bool stays = true;
    if (down && !was_down) {
        now.hit = at;
        drag = at >= T_ROW;
        drag_y = y;
        dragged = false;
    } else if (down) {
        if (drag && y - drag_y >= l.row_pitch && now.top > 0) {
            scroll(-1);                  /* the finger down the screen: the books before */
            drag_y += l.row_pitch;
            dragged = true;
        } else if (drag && drag_y - y >= l.row_pitch && now.top + now.n < now.count) {
            scroll(1);
            drag_y -= l.row_pitch;
            dragged = true;
        }
        if (dragged || at != now.hit)
            now.hit = T_NONE;
    } else if (was_down && now.hit != T_NONE) {
        int what = now.hit;
        now.hit = T_NONE;
        if (what == T_BACK && now.view == V_BOOK) {
            now.view = V_LIST;           /* the list where it stood */
        } else if (what == T_BACK) {
            stays = false;
        } else if (what == T_UP) {
            scroll(-(SHOWN - 1));
        } else if (what == T_DOWN) {
            scroll(SHOWN - 1);
        } else if (what >= T_ROW && what < T_ROW + now.n && now.view == V_LIST) {
            open_book(what - T_ROW);
        }
    }
    if (!down)
        drag = false;
    was_down = down;
    if (stays)
        show();
    return stays;
}
