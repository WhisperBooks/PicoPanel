/* keys.c - a keyboard on the screen (keys.h). NOT product code. */

#include <ctype.h>
#include <stddef.h>
#include <string.h>

#include "keys.h"

/* The keys that are no characters. */
#define K_SHIFT 1
/* ?123, and back to the letters. */
#define K_MODE 2
/* Shift twice within this many ms: capitals until it is touched again. */
#define TWICE_MS 400u
/* Delete held this long begins again ... */
#define HELD_MS 450u
/* ... and then each so many ms. */
#define AGAIN_MS 80u
/* Rows of keys, and the most keys in one. */
#define ROWS 5
/* As said. */
#define ROW_MAX 10

/* Colours, a dark phone's. */
#define C_BACK 0x1B1C1F
/* A key. */
#define C_KEY 0x484B50
/* A key that is no character. */
#define C_OTHER 0x303338
/* A key touched. */
#define C_TOUCHED 0x74787F
/* The key as it comes up over the finger. */
#define C_UP 0x8A8F97
/* The letters. */
#define C_TEXT 0xF1F3F4
/* The key that ends it, and its word. */
#define C_DONE 0xFFBE28
/* As said. */
#define C_DONE_TEXT 0x1B1C1F

/* A key: its place in twentieths of the width. */
typedef struct {
    /* Its character, K_ or KEYS_; 0: no key. */
    char code;
    /* Where it begins. */
    uint8_t x;
    /* How wide it is. */
    uint8_t w;
} keyplace_t;

/* The two layers' rows but the last; a K_SHIFT and a KEYS_BACK are put beside
   the fourth's. The signs stand as on Android's. */
static const char *const rows[2][ROWS - 1] = {
    {"1234567890", "qwertyuiop", "asdfghjkl", "zxcvbnm"},
    {"1234567890", "@#$_&-+()/", "*\"':;!?%=^", "~`|\\{}[]"},
};

/* The word on the ending key. */
static const char *done_word = "Done";
/* A place that jumps is another finger's. */
static bool two;
/* How it looks now. */
static keys_look_t look;
/* It is touched; where, last. */
static bool down;
/* As said. */
static int last_x, last_y;
/* When shift was last touched, when delete comes again, in ms. */
static uint32_t shift_ms, back_ms;
/* The touch began on delete: it stays there. */
static bool deleting;

/* ---- the keys' places --------------------------------------------------------- */

/* The picture's width, a row's height, the first one's top. */
static void sizes(int *w, int *kh, int *top) {
    int h;
    screen_grab_size(w, &h);
    *kh = h >= 320 ? 40 : 26;
    *top = h - ROWS * *kh;
}

/* Row r of a layer into out; returns how many keys. */
static int row_of(int layer, int r, keyplace_t out[ROW_MAX]) {
    int n = 0;
    if (r == ROWS - 1) {                 /* the last row */
        const keyplace_t last[] = {{K_MODE, 0, 3}, {layer ? '<' : ',', 3, 2}, {' ', 5, 10},
                                   {layer ? '>' : '.', 15, 2}, {KEYS_DONE, 17, 3}};
        memcpy(out, last, sizeof last);
        return (int)(sizeof last / sizeof last[0]);
    }
    const char *s = rows[layer][r];
    int len = (int)strlen(s), x = (20 - 2 * len) / 2;
    if (r == ROWS - 2) {                 /* shift and delete beside it; no shift with the signs */
        x = layer ? 0 : 3;
        if (!layer)
            out[n++] = (keyplace_t){K_SHIFT, 0, 3};
    }
    for (; *s; s++, x += 2)
        out[n++] = (keyplace_t){*s, (uint8_t)x, 2};
    if (r == ROWS - 2)
        out[n++] = (keyplace_t){KEYS_BACK, (uint8_t)x, (uint8_t)(20 - x)};
    return n;
}

/* Key number k (from 1: rows of ROW_MAX) of a layer; its row into *r. */
static keyplace_t key_of(int layer, int k, int *r) {
    keyplace_t row[ROW_MAX];
    *r = (k - 1) / ROW_MAX;
    int i = (k - 1) % ROW_MAX;
    if (k < 1 || *r >= ROWS || i >= row_of(layer, *r, row))
        return (keyplace_t){0, 0, 0};
    return row[i];
}

/* The number of the key at x, y, 0 above them all. A third of a key above the
   first row is still that row, and beside a row's end is its last key: there is
   nothing else a finger there can mean. */
static int key_at(int x, int y) {
    int w, kh, top;
    sizes(&w, &kh, &top);
    if (y < top - kh / 3)
        return 0;
    int r = y < top ? 0 : (y - top) / kh;
    if (r >= ROWS)
        r = ROWS - 1;
    keyplace_t row[ROW_MAX];
    int n = row_of(look.layer, r, row), i = 0;
    while (i < n - 1 && x * 20 >= (row[i].x + row[i].w) * w)
        i++;
    return r * ROW_MAX + i + 1;
}

/* It is a character's key that comes up over the finger: not the bar's. */
static bool comes_up(char code) {
    return code > ' ';
}

/* The first row of pixels (keys.h). */
int keys_top(void) {
    int w, kh, top;
    sizes(&w, &kh, &top);
    return top;
}

/* A character's middle (keys.h). */
bool keys_middle(char c, int *x, int *y) {
    int w, kh, top;
    sizes(&w, &kh, &top);
    for (int r = 0; r < ROWS; r++) {
        keyplace_t row[ROW_MAX];
        int n = row_of(look.layer, r, row);
        for (int i = 0; i < n; i++)
            if (c >= ' ' && row[i].code == (char)tolower((unsigned char)c)) {
                *x = (2 * row[i].x + row[i].w) * w / 40;
                *y = top + r * kh + kh / 2;
                return true;
            }
    }
    return false;
}

/* ---- the touch ------------------------------------------------------------------ */

/* Begins (keys.h). */
void keys_start(const char *done, bool two_fingers) {
    done_word = done;
    two = two_fingers;
    memset(&look, 0, sizeof look);
    down = deleting = false;
    shift_ms = 0;
}

/* The finger is put on a key. Delete is done at once. */
static int put_on(int k, uint32_t ms) {
    int r;
    look.key = (uint8_t)k;
    deleting = key_of(look.layer, k, &r).code == KEYS_BACK;
    back_ms = ms + HELD_MS;
    return deleting ? KEYS_BACK : 0;
}

/* The finger is let go, or another one is put down: the key it was on counts. */
static int let_go(uint32_t ms) {
    int r;
    char code = key_of(look.layer, look.key, &r).code;
    look.key = 0;
    if (deleting)                        /* done already */
        return 0;
    if (code == K_SHIFT) {
        bool twice = look.shift == 1 && ms - shift_ms < TWICE_MS;
        look.shift = twice ? 2 : look.shift ? 0 : 1;
        shift_ms = ms;
        return 0;
    }
    if (code == K_MODE) {
        look.layer = !look.layer;
        look.shift = 0;
        return 0;
    }
    if (code >= ' ' && look.shift && !look.layer) {
        code = (char)toupper((unsigned char)code);
        if (look.shift == 1 && isalpha((unsigned char)code))
            look.shift = 0;
    }
    return code;
}

/* The touch (keys.h). */
int keys_touch(bool now, int x, int y, uint32_t ms) {
    int got = 0;
    if (now && !down) {
        got = put_on(key_at(x, y), ms);
    } else if (now) {
        int w, kh, top, dx = x - last_x, dy = y - last_y, r;
        sizes(&w, &kh, &top);
        if (two && dx * dx + dy * dy > w * w / 64) {
            /* more than a key in one reading: the next finger came down before
               the last was up, as quick typing does. Delete under it waits for
               the next time round: one thing is given back at a time. */
            got = let_go(ms);
            (void)put_on(key_at(x, y), ms - HELD_MS);
        } else if (deleting) {
            if ((int32_t)(ms - back_ms) >= 0) {
                back_ms = ms + AGAIN_MS;
                got = KEYS_BACK;
            }
        } else if (x != last_x || y != last_y) {
            /* slid: to a character; a key of another kind has to be touched */
            int k = key_at(x, y);
            char was = key_of(look.layer, look.key, &r).code, is = key_of(look.layer, k, &r).code;
            if (k != look.key)
                look.key = is >= ' ' && (was >= ' ' || !look.key) ? (uint8_t)k : 0;
        }
    } else if (down) {
        got = let_go(ms);
        deleting = false;
    }
    down = now;
    last_x = x;
    last_y = y;
    return got;
}

/* How it looks (keys.h). */
keys_look_t keys_look(void) {
    return look;
}

/* ---- the picture ------------------------------------------------------------------ */

/* The rows of pixels a touched key takes, itself and as it comes up. */
static void key_rows(const keys_look_t *l, int *y0, int *y1) {
    int w, kh, top, r;
    sizes(&w, &kh, &top);
    keyplace_t k = key_of(l->layer, l->key, &r);
    int a = top + r * kh, b = a + kh;
    if (comes_up(k.code))
        a -= kh + kh / 4;
    *y0 = a < *y0 ? a : *y0;
    *y1 = b > *y1 ? b : *y1;
}

/* What differs (keys.h). */
bool keys_differ(const keys_look_t *a, const keys_look_t *b, int *y0, int *y1) {
    int w, h;
    screen_grab_size(&w, &h);
    *y0 = h;
    *y1 = 0;
    if (a->layer != b->layer || a->shift != b->shift) {
        *y0 = keys_top();
        *y1 = h;
    } else if (a->key == b->key) {
        return false;
    }
    if (a->key)
        key_rows(a, y0, y1);
    if (b->key)
        key_rows(b, y0, y1);
    return true;
}

/* Draws it (keys.h). */
void keys_paint(const screen_canvas_t *to, const keys_look_t *l) {
    int w, kh, top;
    sizes(&w, &kh, &top);
    bool big = w >= 480;
    int gap = big ? 2 : 1, round = big ? 6 : 3;
    const screen_font_t *font = big ? FONT_24 : FONT_16, *small = big ? FONT_16 : FONT_12;
    screen_box(to, 0, top, w, ROWS * kh, C_BACK);
    for (int r = 0; r < ROWS; r++) {
        keyplace_t row[ROW_MAX];
        int n = row_of(l->layer, r, row), y = top + r * kh;
        if (y + kh <= to->y0 || y >= to->y1)
            continue;
        for (int i = 0; i < n; i++) {
            char code = row[i].code;
            bool hit = l->key == r * ROW_MAX + i + 1;
            int x = row[i].x * w / 20, kw = row[i].w * w / 20, mid = x + kw / 2, my = y + kh / 2;
            uint32_t back = code == KEYS_DONE ? C_DONE : code >= ' ' ? C_KEY : C_OTHER;
            if (hit)
                back = C_TOUCHED;
            screen_round(to, x + gap, y + gap + 1, kw - 2 * gap, kh - 2 * gap - 2, round, back);
            char one[2] = {l->shift && !l->layer ? (char)toupper((unsigned char)code) : code, '\0'};
            if (code == K_SHIFT)
                screen_label_mid(to, mid, my, font, l->shift == 2 ? SIGN_CAPS : l->shift ? SIGN_SHIFTED : SIGN_SHIFT,
                                 l->shift ? C_DONE : C_TEXT);
            else if (code == KEYS_BACK)
                screen_label_mid(to, mid, my, font, SIGN_BACK, C_TEXT);
            else if (code == K_MODE)
                screen_label_mid(to, mid, my, small, l->layer ? "ABC" : "?123", C_TEXT);
            else if (code == KEYS_DONE)
                screen_label_mid(to, mid, my, small, done_word, hit ? C_TEXT : C_DONE_TEXT);
            else
                screen_label_mid(to, mid, my, font, one, C_TEXT);
        }
    }
    int r;
    keyplace_t k = key_of(l->layer, l->key, &r);
    if (!comes_up(k.code))
        return;
    /* over the finger, as wide as a key and a half, inside the screen */
    int kw = w * 3 / 20, uh = kh + kh / 4, x = (2 * k.x + k.w) * w / 40 - kw / 2, y = top + r * kh - uh;
    x = x < 0 ? 0 : x + kw > w ? w - kw : x;
    char one[2] = {l->shift && !l->layer ? (char)toupper((unsigned char)k.code) : k.code, '\0'};
    screen_round(to, x, y + 1, kw, uh - 1, round + 2, C_UP);
    screen_label_mid(to, x + kw / 2, y + uh / 2, big ? FONT_36 : FONT_24, one, 0xFFFFFF);
}
