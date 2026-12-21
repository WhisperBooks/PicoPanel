/* pairui.c - pairing on the panel's own screen (pairui.h). NOT product code. */

#include <stdio.h>
#include <string.h>

#include "pico/stdlib.h"

#include "link.h"
#include "pairui.h"
#include "screen.h"

/* Colours: wifiui.c's. */
#define C_BACK 0x101D38
/* A row. */
#define C_ROW 0x1D2C50
/* What is touched. */
#define C_TOUCHED 0x3B5290
/* A button, a digit's key. */
#define C_BUTTON 0x2B3D6B
/* The text. */
#define C_TEXT 0xF7EFDD
/* Text that matters less. */
#define C_DIM 0x9FB0D0
/* The title, what is typed. */
#define C_TITLE 0xFFBE28

/* Rows of a list on the screen at a time. */
#define SHOWN 5
/* The list's rows at most: the readers heard that are not paired, four of them
   at most, then every pairing (LINK_ROWS). */
#define ROWS_MAX (LINK_ROWS + 4)
/* Digits of a code at most (link_pair_confirm's). */
#define CODE_MAX 12
/* The lists are read again this often, in ms. */
#define ROWS_MS 500u
/* A reader asked that has not answered in this long is given up here, in ms -
   the link gives it up after 30 s itself and says so (10 until delivery 112,
   and 15 here: the owner's Fire Stick took "slightly over 10s"). */
#define ANSWER_MS 35000u

/* HOW A READER IS PAIRED (delivery 111; the owner 2026-12-21 09:21 - the words
   and their six lines are his: "On the paired readers menu change the
   instructions to..."). Under the list's rows where all of it fits; where it
   does not, behind "Help" at the foot's right, on a page of its own ("The full
   text will only fit when there are less than 1 paired readers so add a Help
   button on the bottom right that repeats these instructions when they won't
   fit on the screen"). The same in both places but for where the list is: under
   its rows the reader will appear "above", on the page of its own "on the list"
   (09:26: ""on this list" change to "above" / On the Help screen make the text
   "on the list""). */
/* How many lines it is. */
#define HELP_LINES 6
/* Which of the two: under the list's rows, on the page behind "Help". */
enum { HELP_UNDER = 0, HELP_PAGE };
/* The lines of each. */
static const char *const help_lines[2][HELP_LINES] = {
    {
        "Open a Reader then select...",
        "Menu -> Library -> Private",
        "The reader will appear above",
        "marked pair.",
        "Tap on it and enter the",
        "code shown on the reader",
    },
    {
        "Open a Reader then select...",
        "Menu -> Library -> Private",
        "The reader will appear on",
        "the list marked pair.",
        "Tap on it and enter the",
        "code shown on the reader",
    },
};

/* What may be touched. */
enum {
    /* Nothing. */
    T_NONE = 0,
    /* A row of the list: T_ROW + 0 to SHOWN - 1. */
    T_ROW,
    /* The three buttons at the foot. */
    T_LEFT = T_ROW + SHOWN,
    /* As said. */
    T_MID,
    /* As said. */
    T_RIGHT,
    /* A digit's key: T_DIGIT + 0 to 9. */
    T_DIGIT,
    /* The last digit taken away. */
    T_RUB = T_DIGIT + 10,
    /* One past the last. */
    T_END
};

/* What is shown. */
typedef enum {
    /* THE ONE LIST (delivery 107; two before, "Pair a reader" and "Paired readers",
       with "Paired" / "Nearby" to change between - the owner 2026-12-20 21:46:
       "the first screen says no reader is heard (untrue) ... These screens can be
       combined as the pair screen just waits for a pairing request anyway so
       everything is cleaner"): the readers heard that are not paired - touched,
       they are asked to pair -, then the pairings - touched, one may be ended. */
    V_LIST = 0,
    /* A reader was asked to pair: its answer is waited for. */
    V_ASKING,
    /* It shows a code: typed here. */
    V_CODE,
    /* The code was sent: its answer is waited for. */
    V_SENDING,
    /* Something to be read, and "OK". */
    V_SAID,
    /* "End the pairing with ...?" */
    V_ENDING,
    /* How a reader is paired (help_lines), and "Back" to the list: "Help" at the
       list's foot leads here when the list leaves no room for it (delivery 111). */
    V_HELP
} view_t;

/* What the picture is made from. */
typedef struct {
    /* What is shown, and what "OK" of V_SAID leads to. */
    view_t view, after;
    /* The list's rows (a pairing's has `paired`), how many, and the first one on
       the screen. */
    link_row_t rows[ROWS_MAX];
    /* As said. */
    int n, first;
    /* The reader asked, or whose pairing is to end; its row's slot. */
    char who[LINK_HOME_WHO];
    /* As said. */
    int slot;
    /* Of the pairing to end: when it was last seen, the beginning of its id
       (link_row_t's). */
    char when[8];
    /* As said. */
    char id8[9];
    /* What is typed of the code. NOT LOGGED; wiped when sent or left. */
    char code[CODE_MAX + 1];
    /* What is to be read (V_SAID), and whether it is good news. */
    char said[120];
    /* As said. */
    bool good;
    /* What is touched (T_). */
    int hit;
} pair_t;

/* What is to be shown, and what the picture shows: core 1 reads the second,
   changed only while screen_ready(). */
static pair_t now, shown;
/* All of the picture is to be drawn. */
static bool redraw;
/* It was touched at the last look. */
static bool was_down;
/* When the list was last read, and when a reader was last asked, in ms. */
static uint32_t rows_ms, asked_ms;
/* The link's answer to the last asking is in (answered), what it was, and its
   words. */
static bool answered, answer_ok;
/* As said. */
static char answer_text[120];

/* ---- the places ------------------------------------------------------------- */

/* A box. */
typedef struct {
    /* Its left top corner, its size. */
    int x, y, w, h;
} box_t;

/* Where things are, by the picture's size: the Presto's 240 x 240 - THE MAIN
   PANEL (the owner 2026-12-20 19:12), what this is drawn for -, the ResTouch's
   480 x 320. */
typedef struct {
    /* The picture is the wide one. */
    bool big;
    /* The picture's size, the margin at its sides. */
    int w, h, m;
    /* The line the title stands on, and the rule under it. */
    int head, rule;
    /* The first row's top, a row's height, how far the next is. */
    int row, row_h, row_pitch;
    /* The foot's buttons: their top, height, width, and the gap between two. */
    int foot, foot_h, slot_w, gap;
    /* The digits' keys: the first row's top, a key's height, how far the next
       row is. */
    int pad, key_h, key_pitch;
    /* How far a line of text is under the one before. */
    int pitch;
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
    l->gap = l->big ? 8 : 6;
    l->slot_w = (l->w - 2 * l->m - 2 * l->gap) / 3;
    l->pad = l->big ? 88 : 68;
    l->key_h = l->big ? 50 : 38;
    l->key_pitch = l->big ? 58 : 42;
    l->pitch = l->big ? 24 : 18;
}

/* The line the first of help_lines stands on under a list of n rows: under the
   rows; under "No reader is paired." and a line left empty when there are
   none. */
static int help_top(const lay_t *l, int n) {
    return n == 0 ? l->row + 3 * l->pitch : l->row + n * l->row_pitch + l->pitch;
}

/* All of help_lines has room under a list of n rows: its last line, and what
   hangs under that line (a third of the pitch), clear of the foot's buttons.
   By the two layouts: with no row or one, on either panel. */
static bool help_fits(const lay_t *l, int n) {
    return n <= SHOWN && help_top(l, n) + (HELP_LINES - 1) * l->pitch + l->pitch / 3 <= l->foot;
}

/* Where a thing is. */
static box_t place_of(const lay_t *l, int what) {
    if (what >= T_ROW && what < T_ROW + SHOWN)
        return (box_t){l->m, l->row + (what - T_ROW) * l->row_pitch, l->w - 2 * l->m, l->row_h};
    if (what >= T_LEFT && what <= T_RIGHT)
        return (box_t){l->m + (what - T_LEFT) * (l->slot_w + l->gap), l->foot, l->slot_w, l->foot_h};
    if (what == T_DIGIT)                 /* 0: between "Cancel" and "OK" */
        return (box_t){l->m + l->slot_w + l->gap, l->foot, l->slot_w, l->foot_h};
    if (what > T_DIGIT && what < T_DIGIT + 10) {
        int i = what - T_DIGIT - 1;      /* 1 to 9: three rows of three */
        return (box_t){l->m + (i % 3) * (l->slot_w + l->gap), l->pad + (i / 3) * l->key_pitch, l->slot_w, l->key_h};
    }
    if (what == T_RUB) {
        int w = l->big ? 100 : 52, h = l->big ? 44 : 34;
        return (box_t){l->w - l->m - w, l->pad - h - (l->big ? 8 : 6), w, h};
    }
    return (box_t){0, 0, 0, 0};
}

/* The word on a foot button in a view; NULL when it is not there. "Help" is at
   the list's right only when its text is not under the rows (help_fits). */
static const char *foot_word(const pair_t *p, int what) {
    lay_t l;
    switch (p->view) {
    case V_LIST:
        layout(&l);
        return what == T_LEFT ? "Back"
             : what == T_MID && p->n > SHOWN ? "More"
             : what == T_RIGHT && !help_fits(&l, p->n) ? "Help" : NULL;
    case V_ASKING:
    case V_SENDING:
    case V_HELP:
        return what == T_LEFT ? "Back" : NULL;
    case V_CODE:
        return what == T_LEFT ? "Cancel" : what == T_RIGHT ? "OK" : NULL;
    case V_SAID:
        return what == T_RIGHT ? "OK" : NULL;
    case V_ENDING:
        return what == T_LEFT ? "Keep" : what == T_RIGHT ? "End it" : NULL;
    }
    return NULL;
}

/* A thing is there to be touched, as p is. */
static bool there(const pair_t *p, int what) {
    if (what >= T_ROW && what < T_ROW + SHOWN)
        return p->view == V_LIST && p->first + (what - T_ROW) < p->n;
    if (what >= T_LEFT && what <= T_RIGHT)
        return foot_word(p, what) != NULL;
    if (what >= T_DIGIT && what <= T_RUB)
        return p->view == V_CODE;
    return false;
}

/* What is at x, y (T_). */
static int thing_at(int x, int y) {
    lay_t l;
    layout(&l);
    for (int t = T_ROW; t < T_END; t++) {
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
    char t[64];
    snprintf(t, sizeof t, "%.*s", (int)sizeof t - 1, text);
    for (size_t n = strlen(t); n > 2 && screen_label_width(font, t) > w; n--) {
        t[n - 1] = '\0';
        t[n - 2] = t[n - 3] = '.';
    }
    screen_label(to, x, y, font, t, rgb);
}

/* Text over as many lines as it takes, broken at its blanks, each w pixels at
   most (a word longer than that is cut); lines of them at most. */
static void paint_words(const screen_canvas_t *to, int x, int y, int w, int pitch, const screen_font_t *font,
                        const char *text, uint32_t rgb, int lines) {
    char line[64];
    while (*text && lines-- > 0) {
        size_t fit = 0, n = 0;
        /* as many words as fit */
        while (text[n] && n < sizeof line - 1) {
            size_t end = n;
            while (text[end] && text[end] != ' ' && end < sizeof line - 1)
                end++;
            memcpy(line, text, end);
            line[end] = '\0';
            if (screen_label_width(font, line) > w && fit > 0)
                break;
            fit = end;
            n = end;
            while (text[n] == ' ')
                n++;
        }
        memcpy(line, text, fit);
        line[fit] = '\0';
        label_cut(to, x, y, w, font, line, rgb);
        text += fit;
        while (*text == ' ')
            text++;
        y += pitch;
    }
}

/* help_lines for a place (HELP_UNDER, HELP_PAGE), the first standing on y, each
   cut to w pixels should a font ever be too wide for one. */
static void paint_help(const screen_canvas_t *to, int which, int x, int y, int w, int pitch,
                       const screen_font_t *font, uint32_t rgb) {
    for (int i = 0; i < HELP_LINES; i++)
        label_cut(to, x, y + i * pitch, w, font, help_lines[which][i], rgb);
}

/* A button or a key with its word, lit when it is what is touched. */
static void paint_key(const screen_canvas_t *to, const lay_t *l, int what, const char *word,
                      const screen_font_t *font) {
    box_t b = place_of(l, what);
    screen_round(to, b.x, b.y, b.w, b.h, l->big ? 6 : 4, shown.hit == what ? C_TOUCHED : C_BUTTON);
    screen_label_mid(to, b.x + b.w / 2, b.y + b.h / 2, font, word, C_TEXT);
}

/* The picture (screen_paint_fn). */
static void paint(const screen_canvas_t *to) {
    const pair_t *p = &shown;
    lay_t l;
    layout(&l);
    const screen_font_t *large = l.big ? FONT_24 : FONT_16, *small = l.big ? FONT_16 : FONT_12;
    int pitch = l.pitch, text_w = l.w - 2 * l.m;
    char text[96];
    screen_box(to, 0, 0, l.w, l.h, C_BACK);
    for (int t = T_LEFT; t <= T_RIGHT; t++)
        if (foot_word(p, t))
            paint_key(to, &l, t, foot_word(p, t), small);
    if (p->view == V_CODE) {
        /* whose code, what is typed of it, the key that takes a digit back, the digits */
        snprintf(text, sizeof text, "Code on %.25s:", p->who);   /* the longest name fits the Presto's line */
        label_cut(to, l.m, l.big ? 26 : 18, text_w, small, text, C_DIM);
        box_t rub = place_of(&l, T_RUB);
        screen_label(to, l.m, rub.y + rub.h - (l.big ? 8 : 6), l.big ? FONT_36 : FONT_24, p->code, C_TITLE);
        paint_key(to, &l, T_RUB, SIGN_BACK, large);   /* the keyboard's own sign (keys.c) - the owner 20:09 */
        for (int d = 0; d < 10; d++) {
            const char digit[2] = {(char)('0' + d), '\0'};
            paint_key(to, &l, T_DIGIT + d, digit, large);
        }
        return;
    }
    screen_label(to, l.m, l.head, large, p->view == V_HELP ? "Help" : "Paired Readers", C_TITLE);
    screen_box(to, l.m, l.rule, text_w, l.big ? 2 : 1, C_ROW);
    int y = l.row + pitch;
    switch (p->view) {
    case V_LIST: {
        int rows = p->n - p->first < SHOWN ? p->n - p->first : SHOWN;
        for (int i = 0; i < rows; i++) {
            const link_row_t *r = &p->rows[p->first + i];
            box_t b = place_of(&l, T_ROW + i);
            /* at the row's right end: for a pairing when its reader was last seen
               (a good call of its own) - two of one name are told apart by it; for
               a reader heard and not paired, "Pair": touched, it is asked - a
               button's colour for it. "not seen" is not since the panel started:
               the times are kept in memory and gone with a restart, so after one
               every pairing says it until its reader asks for something. It said
               "unused" until delivery 113 (the owner 2026-12-21 13:28, of a row of
               the Presto restarted five minutes before: "The "unused" reader is
               actually just offline or specifically not open"). */
            const char *word = !r->paired ? "Pair" : r->when[0] ? r->when : "not seen";
            int mark = screen_label_width(small, word) + l.m;
            screen_round(to, b.x, b.y, b.w, b.h, l.big ? 6 : 4,
                         p->hit == T_ROW + i ? C_TOUCHED : r->paired ? C_ROW : C_BUTTON);
            label_cut(to, b.x + l.m, b.y + b.h / 2 + (l.big ? 6 : 4), b.w - 2 * l.m - mark, small, r->name, C_TEXT);
            screen_label(to, b.x + b.w - mark, b.y + b.h / 2 + (l.big ? 6 : 4), small, word,
                         r->paired ? C_DIM : C_TITLE);
        }
        /* under the rows, where there is room for all of it: how a reader is
           paired - else "Help" at the foot has it (foot_word) */
        if (p->n == 0)
            screen_label(to, l.m, y, small, "No reader is paired.", C_TEXT);
        if (help_fits(&l, p->n))
            paint_help(to, HELP_UNDER, l.m, help_top(&l, p->n), text_w, pitch, small, C_DIM);
        break;
    }
    case V_HELP:
        paint_help(to, HELP_PAGE, l.m, y, text_w, pitch, small, C_TEXT);
        break;
    case V_ASKING:                       /* and that it may be a while: a Fire Stick's ten seconds and more */
        snprintf(text, sizeof text, "Asking %.25s ...", p->who);
        paint_words(to, l.m, y, text_w, pitch, small, text, C_TEXT, 3);
        paint_words(to, l.m, y + 3 * pitch, text_w, pitch, small,
                    "It shows a code when it has heard. Some readers take half a minute.", C_DIM, 3);
        break;
    case V_SENDING:
        snprintf(text, sizeof text, "Sending the code to %.25s ...", p->who);
        paint_words(to, l.m, y, text_w, pitch, small, text, C_TEXT, 3);
        break;
    case V_SAID:
        paint_words(to, l.m, y, text_w, pitch, small, p->said, p->good ? C_TEXT : C_TITLE, 6);
        break;
    case V_ENDING:
        snprintf(text, sizeof text, "End the pairing with %.25s?", p->who);
        paint_words(to, l.m, y, text_w, pitch, small, text, C_TEXT, 3);
        if (strcmp(p->when, "seen") == 0)
            snprintf(text, sizeof text, "Seen since the panel started. Its id begins %.8s.", p->id8);
        else if (p->when[0])
            snprintf(text, sizeof text, "Last seen %.7s. Its id begins %.8s.", p->when, p->id8);
        else
            snprintf(text, sizeof text, "Not seen since the panel started. Its id begins %.8s.", p->id8);
        paint_words(to, l.m, y + 2 * pitch + pitch / 2, text_w, pitch, small, text, C_TEXT, 2);
        paint_words(to, l.m, y + 5 * pitch, text_w, pitch, small,
                    "It gets no books from this panel until it is paired again.", C_DIM, 2);
        break;
    default:
        break;
    }
}

/* Draws it again where it changed; not yet when the one before is being
   drawn. A key touched or a digit typed: its rows; anything else: all. */
static void show(void) {
    if (!redraw && memcmp(&now, &shown, sizeof now) == 0)
        return;
    if (!screen_ready())
        return;
    lay_t l;
    layout(&l);
    int y0 = 0, y1 = l.h;
    pair_t same;                         /* as now, but for what is touched and typed */
    memcpy(&same, &now, sizeof same);
    same.hit = shown.hit;
    memcpy(same.code, shown.code, sizeof same.code);
    if (!redraw && memcmp(&same, &shown, sizeof same) == 0) {
        y0 = l.h;
        y1 = 0;
        const int hits[2] = {now.hit, shown.hit};
        for (int i = 0; i < 2 && now.hit != shown.hit; i++) {
            box_t b = place_of(&l, hits[i]);
            if (hits[i] != T_NONE && b.y < y0)
                y0 = b.y;
            if (hits[i] != T_NONE && b.y + b.h > y1)
                y1 = b.y + b.h;
        }
        if (strcmp(now.code, shown.code) != 0) {
            y0 = 0;
            y1 = y1 > l.pad ? y1 : l.pad;
        }
    }
    memcpy(&shown, &now, sizeof shown);
    redraw = false;
    if (y0 < y1)
        screen_paint(paint, y0, y1);
}

/* ---- what happens ----------------------------------------------------------- */

/* The link's answer to an asking (link_done_fn): kept for the next step. */
static void link_said(bool ok, const char *text) {
    answer_ok = ok;
    snprintf(answer_text, sizeof answer_text, "%s", text);
    answered = true;
}

/* Something to be read, then "OK" to view after. */
static void say(const char *text, bool good, view_t after) {
    snprintf(now.said, sizeof now.said, "%s", text);
    now.good = good;
    now.after = after;
    now.view = V_SAID;
}

/* The list read again: the readers heard that are not paired - four at most -,
   then the pairings. */
static void rows_read(void) {
    memset(now.rows, 0, sizeof now.rows);
    int heard = link_readers_rows(now.rows, LINK_ROWS), n = 0;
    for (int i = 0; i < heard && n < ROWS_MAX - LINK_ROWS; i++)
        if (!now.rows[i].paired)
            now.rows[n++] = now.rows[i];
    memset(&now.rows[n], 0, (size_t)(ROWS_MAX - n) * sizeof now.rows[0]);
    now.n = n + link_pairs_rows(&now.rows[n], LINK_ROWS);
    if (now.first >= now.n)
        now.first = 0;
    rows_ms = to_ms_since_boot(get_absolute_time());
}

/* A list put on, from its top. */
static void list(view_t view) {
    now.view = view;
    now.first = 0;
    rows_read();
}

/* What was let go of. False when the screen is left. */
static bool touched(int what) {
    char text[120];
    if (what >= T_ROW && what < T_ROW + SHOWN) {
        const link_row_t *r = &now.rows[now.first + (what - T_ROW)];
        snprintf(now.who, sizeof now.who, "%s", r->name);
        now.slot = r->slot;
        memcpy(now.when, r->when, sizeof now.when);
        memcpy(now.id8, r->id8, sizeof now.id8);
        if (r->paired) {                 /* a pairing: "End the pairing with ...?" */
            now.view = V_ENDING;
        } else if (link_pair_ask_at(r->slot, r->name, link_said)) {
            answered = false;
            asked_ms = to_ms_since_boot(get_absolute_time());
            now.view = V_ASKING;
        } else {
            snprintf(text, sizeof text, "%s cannot be asked now: it is heard no more, or another is being asked.",
                     now.who);
            say(text, false, V_LIST);
        }
        return true;
    }
    if (what >= T_DIGIT && what < T_DIGIT + 10) {
        size_t n = strlen(now.code);
        if (n < CODE_MAX) {
            now.code[n] = (char)('0' + (what - T_DIGIT));
            now.code[n + 1] = '\0';
        }
        return true;
    }
    if (what == T_RUB) {
        size_t n = strlen(now.code);
        if (n > 0)
            now.code[n - 1] = '\0';
        return true;
    }
    if (what == T_MID) {                 /* "More": the next rows, round to the first */
        now.first = now.first + SHOWN < now.n ? now.first + SHOWN : 0;
        return true;
    }
    switch (now.view) {
    case V_LIST:
        if (what == T_LEFT)
            return false;                /* "Back": it is left */
        if (what == T_RIGHT)
            now.view = V_HELP;           /* "Help": how a reader is paired */
        break;
    case V_HELP:
        now.view = V_LIST;               /* "Back": the list it was asked from, at the rows it showed */
        rows_read();
        break;
    case V_ASKING:
    case V_SENDING:
        list(V_LIST);                    /* "Back": the answer, when it comes, is for nobody */
        break;
    case V_CODE:
        if (what == T_RIGHT && now.code[0]) {
            bool sent = link_pair_confirm(now.code, link_said);
            memset(now.code, 0, sizeof now.code);   /* sent or not: gone from here */
            if (sent) {
                answered = false;
                asked_ms = to_ms_since_boot(get_absolute_time());
                now.view = V_SENDING;
            } else {
                say("The code could not be sent: it is too old, or another is being asked. Ask the reader again.",
                    false, V_LIST);
            }
        } else if (what == T_LEFT) {
            memset(now.code, 0, sizeof now.code);
            list(V_LIST);
        }
        break;
    case V_SAID:
        if (now.after == V_CODE)
            now.view = V_CODE;
        else
            list(now.after);
        break;
    case V_ENDING:
        if (what == T_RIGHT) {
            bool ended = link_pair_end(now.slot, now.who);
            snprintf(text, sizeof text,
                     ended ? "The pairing with %s is ended."
                           : "The pairing with %s is NOT ended: the card could not be written, or the list has "
                             "changed.",
                     now.who);
            say(text, ended, V_LIST);
        } else {
            list(V_LIST);
        }
        break;
    }
    return true;
}

/* ---- what the home screen calls ----------------------------------------------- */

/* Puts it on (pairui.h). */
void pairui_open(void) {
    memset(&now, 0, sizeof now);
    answered = false;
    was_down = false;
    redraw = true;
    list(V_LIST);
}

/* Drawn whole again (pairui.h). */
void pairui_redraw(void) {
    redraw = true;
    was_down = false;
    now.hit = T_NONE;
}

/* Takes it off (pairui.h). */
void pairui_close(void) {
    memset(&now, 0, sizeof now);         /* what was typed with it */
    memset(answer_text, 0, sizeof answer_text);
    answered = false;
    was_down = false;
    memset(&shown, 0, sizeof shown);     /* and the copy the picture was drawn from */
}

/* Each time round (pairui.h). */
bool pairui_step(bool down, int x, int y) {
    uint32_t ms = to_ms_since_boot(get_absolute_time());
    char text[120];
    /* the lists as they are now, twice a second */
    if (now.view == V_LIST && ms - rows_ms >= ROWS_MS)
        rows_read();
    /* a reader's answer, or none */
    if (now.view == V_ASKING || now.view == V_SENDING) {
        if (answered && now.view == V_ASKING) {
            if (answer_ok) {
                memset(now.code, 0, sizeof now.code);
                now.view = V_CODE;
            } else {
                say(answer_text, false, V_LIST);
            }
        } else if (answered) {
            if (answer_ok) {
                snprintf(text, sizeof text, "Paired with %s.", now.who);
                say(text, true, V_LIST);
            } else {
                say(answer_text, false, V_CODE);   /* a wrong code: typed again */
            }
        } else if (ms - asked_ms >= ANSWER_MS) {
            snprintf(text, sizeof text, "%s did not answer.", now.who);
            say(text, false, V_LIST);
        }
        answered = false;
    }
    /* a thing is what the finger came down on, nothing once it has left it, and
       counts when it is let go there */
    int at = down ? thing_at(x, y) : T_NONE;
    bool stays = true;
    if (down && !was_down) {
        now.hit = at;
    } else if (down && at != now.hit) {
        now.hit = T_NONE;
    } else if (!down && was_down && now.hit != T_NONE) {
        int what = now.hit;
        now.hit = T_NONE;
        if (there(&now, what))           /* the view may have changed under the finger */
            stays = touched(what);
    }
    was_down = down;
    if (!stays) {
        pairui_close();
        return false;
    }
    show();
    return true;
}
