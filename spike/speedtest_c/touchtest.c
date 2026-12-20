/* touchtest.c - the touch panel and the keyboard tried out (touchtest.h). NOT
   product code. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pico/stdlib.h"

#include "touchtest.h"
#include "aim.h"
#include "touch.h"
#include "keys.h"
#include "screen.h"

/* Nothing touched for this long: the test ends, in ms. */
#define QUIET_MS 120000u
/* Colours. */
#define C_BACK 0x101D38
/* The text. */
#define C_TEXT 0xF7EFDD
/* The cursor, how it went. */
#define C_HIT 0xFFBE28
/* A letter that is wrong, words of what went wrong. */
#define C_BAD 0xFF6B6B
/* Text that matters less. */
#define C_DIM 0x9FB0D0
/* The field typed into. */
#define C_FIELD 0x26396A
/* The middle of a place touched. */
#define C_DOT 0xFFFFFF

/* Where the test is. */
typedef enum {
    /* Not going. */
    AT_NONE = 0,
    /* The crosses (aim.h). */
    AT_AIM,
    /* The keyboard. */
    AT_KEYS,
    /* All typed: how it went. */
    AT_DONE
} at_t;

/* What is to be typed, a line at a time: every letter of the alphabet, then two
   as a password may be - capitals, digits, signs of the second layer. */
static const char *const parts[] = {"pack my box", "with five", "dozen", "liquor jugs", "Wifi-2026", "a#B{7}!"};
/* How many lines. */
#define PARTS ((int)(sizeof parts / sizeof parts[0]))
/* Characters in a line typed, at most, and its NUL. */
#define LINE_MAX 20
/* Presses measured, at most. */
#define PRESSES_MAX 160

/* WHAT THE PICTURE SHOWS. Core 1 reads it while it draws: changed on core 0
   only while screen_ready() (a copy of `now` below). */
typedef struct {
    /* Where the test is. */
    at_t at;
    /* Words of what went wrong ("" : nothing). */
    char words[SCREEN_LINE_LEN];
    /* The line being typed. */
    int part;
    /* What is typed of it. */
    char typed[LINE_MAX];
    /* How the keyboard looks. */
    keys_look_t keys;
    /* Where the finger is, -1: not on the panel. */
    int x, y;
    /* Characters right at once, and typed in all; how long it took, in s. */
    int right, all, secs;
} shown_t;

/* What the test is at. */
static shown_t now;
/* What the picture shows. */
static shown_t shown;
/* The whole picture is to be drawn. */
static bool redraw;
/* When something was last touched, and the first key was, in ms. */
static uint32_t touched_ms, began_ms;
/* The touch it began with has ended. */
static bool armed;
/* How far each press was from the middle of the key wanted, in pixels. */
static int16_t off_x[PRESSES_MAX], off_y[PRESSES_MAX];
/* How many. */
static int measured;

/* ms since the start. */
static uint32_t now_ms(void) {
    return to_ms_since_boot(get_absolute_time());
}

/* ---- the picture (core 1) --------------------------------------------------- */

/* What is over the keyboard: the line wanted, the field it is typed into. */
static void paint_field(const screen_canvas_t *to, bool big) {
    int w = to->w, m = big ? 16 : 8;
    const screen_font_t *large = big ? FONT_24 : FONT_16, *small = big ? FONT_16 : FONT_12;
    char line[SCREEN_LINE_LEN];
    if (shown.at == AT_DONE) {
        snprintf(line, sizeof line, "%d of %d right at once", shown.right, shown.all);
        screen_label_mid(to, w / 2, big ? 34 : 30, large, line, C_HIT);
        snprintf(line, sizeof line, "%d seconds", shown.secs);
        screen_label_mid(to, w / 2, big ? 64 : 54, small, line, C_TEXT);
        screen_label_mid(to, w / 2, big ? 92 : 80, small, "Touch a key to go again. More in /log", C_DIM);
        return;
    }
    const char *part = parts[shown.part];
    snprintf(line, sizeof line, "Type this (%d of %d):", shown.part + 1, PARTS);
    screen_label(to, m, big ? 18 : 14, small, line, C_DIM);
    screen_label(to, m, big ? 46 : 34, large, part, C_TEXT);
    int fy = big ? 58 : 43, fh = big ? 38 : 26, x = m + m / 2;
    screen_round(to, m, fy, w - 2 * m, fh, big ? 6 : 4, C_FIELD);
    for (int i = 0; shown.typed[i]; i++) {
        char upto[LINE_MAX], one[2] = {shown.typed[i], '\0'};
        snprintf(upto, sizeof upto, "%.*s", i, shown.typed);
        bool right = strncmp(shown.typed, part, (size_t)i + 1) == 0;
        int at = x + screen_label_width(large, upto);
        screen_label(to, at, fy + fh / 2 + large->cap / 2, large, one, right ? C_TEXT : C_BAD);
        if (!right && one[0] == ' ')     /* a blank that is wrong is to be seen too */
            screen_box(to, at, fy + fh - 6, screen_label_width(large, " "), 2, C_BAD);
    }
    screen_box(to, x + screen_label_width(large, shown.typed) + 1, fy + 5, big ? 2 : 1, fh - 10, C_HIT);
    screen_label(to, m, big ? 113 : 84, small, shown.words, C_BAD);
}

/* The test's picture (screen_paint_fn). */
static void paint(const screen_canvas_t *to) {
    int w, h;
    screen_grab_size(&w, &h);
    bool big = w >= 480;
    screen_box(to, 0, 0, w, h, C_BACK);
    paint_field(to, big);
    keys_paint(to, &shown.keys);
    if (shown.x >= 0)
        screen_box(to, shown.x - 2, shown.y - 2, 5, 5, C_DOT);
}

/* Has the picture drawn again where it changed. Not done when the one before is
   being drawn: the next time round. */
static void show(void) {
    if (!redraw && memcmp(&now, &shown, sizeof now) == 0)
        return;
    if (!screen_ready())
        return;
    int w, h, y0, y1;
    screen_grab_size(&w, &h);
    (void)keys_differ(&shown.keys, &now.keys, &y0, &y1);   /* y0 past y1 when nothing does */
    const shown_t *const two[2] = {&shown, &now};
    for (int i = 0; i < 2; i++) {
        if (two[i]->x < 0)
            continue;
        y0 = two[i]->y - 2 < y0 ? two[i]->y - 2 : y0;
        y1 = two[i]->y + 3 > y1 ? two[i]->y + 3 : y1;
    }
    shown_t a, b;                        /* what is over the keyboard differs too? */
    memcpy(&a, &now, sizeof a);          /* the gaps between its parts too: compared as bytes */
    memcpy(&b, &shown, sizeof b);
    a.x = b.x = a.y = b.y = 0;
    memset(&a.keys, 0, sizeof a.keys);
    memset(&b.keys, 0, sizeof b.keys);
    bool all = redraw || now.at != shown.at;
    if (memcmp(&a, &b, sizeof a) != 0) {
        y0 = 0;
        y1 = y1 > keys_top() ? y1 : keys_top();
    }
    memcpy(&shown, &now, sizeof shown);
    if (all)
        screen_paint(paint, 0, h);
    else if (y0 < y1)
        screen_paint(paint, y0 < 0 ? 0 : y0, y1);
    redraw = false;
}

/* Two numbers compared, for qsort. */
static int by_size(const void *a, const void *b) {
    return *(const int16_t *)a - *(const int16_t *)b;
}

/* The lines to type from the first. */
static void keys_again(void) {
    now.at = AT_KEYS;
    now.part = now.right = now.all = now.secs = measured = 0;
    memset(now.typed, 0, sizeof now.typed);
    now.words[0] = '\0';
    began_ms = 0;
    keys_start("Next", !touch_learns());
}

/* ---- the keyboard -------------------------------------------------------------- */

/* All is typed: what the presses were like, in the log, in tenths of a
   millimetre: both pictures are some 72 mm wide. */
static void report(void) {
    int w, h, n = measured, far = 0, root = 0;
    screen_grab_size(&w, &h);
    for (int i = 0; i < n; i++) {
        int d = off_x[i] * off_x[i] + off_y[i] * off_y[i];
        far = d > far ? d : far;
    }
    while (root * root < far)
        root++;
    qsort(off_x, (size_t)n, sizeof off_x[0], by_size);
    qsort(off_y, (size_t)n, sizeof off_y[0], by_size);
    int mx = n ? off_x[n / 2] * 720 / w : 0, my = n ? off_y[n / 2] * 720 / w : 0;
    char words[120];
    touch_words(words, (int)sizeof words);
    printf("touch: %d of %d characters right at once, %d s\n", now.right, now.all, now.secs);
    printf("touch: %d presses: the middle one %d.%d mm %s and %d.%d mm %s of its key's middle, half of them within "
           "%d x %d pixels, the farthest %d.%d mm\n", n, abs(mx) / 10, abs(mx) % 10, mx < 0 ? "left" : "right",
           abs(my) / 10, abs(my) % 10, my < 0 ? "above" : "below", n ? off_x[n * 3 / 4] - off_x[n / 4] : 0,
           n ? off_y[n * 3 / 4] - off_y[n / 4] : 0, root * 720 / w / 10, root * 720 / w % 10);
    printf("touch: %s\n", words);
}

/* A character came from the keyboard, its key let go at x, y: was it the one
   wanted? Only where all before it is right: else any may be meant. */
static void measure(char got, int x, int y) {
    const char *part = parts[now.part];
    size_t n = strlen(now.typed);
    if (n >= strlen(part) || strncmp(now.typed, part, n) != 0)
        return;
    char want = part[n];
    int mx, my;
    if (!began_ms)
        began_ms = now_ms() | 1u;
    now.all++;
    now.right += got == want;
    if (!keys_middle(want, &mx, &my)) {
        printf("touch: '%c' wanted, '%c' came - the other layer's\n", want, got);
        return;
    }
    if (got != want) {
        char last[150];                  /* what the panel said as it was let go (delivery 90) */
        touch_trail(last, sizeof last);
        printf("touch: '%c' wanted, '%c' came, at %d, %d - %d, %d off\n", want, got, x, y, x - mx, y - my);
        printf("touch: its last readings: %s\n", last);
    }
    if (measured < PRESSES_MAX) {
        off_x[measured] = (int16_t)(want == ' ' ? 0 : x - mx);   /* the bar is wide: where along it does not matter */
        off_y[measured++] = (int16_t)(y - my);
    }
}

/* What the keyboard gave: a character, delete, or "Next". */
static void key_came(int got, int x, int y) {
    if (now.at == AT_DONE) {
        keys_again();
        return;
    }
    size_t n = strlen(now.typed);
    const char *part = parts[now.part];
    now.words[0] = '\0';
    if (got == KEYS_BACK) {
        if (n > 0)
            now.typed[n - 1] = '\0';
        return;
    }
    if (got != KEYS_DONE) {
        measure((char)got, x, y);
        if (n < sizeof now.typed - 1)
            now.typed[n] = (char)got;
        return;
    }
    if (strcmp(now.typed, part) != 0) {
        snprintf(now.words, sizeof now.words, "%s", strncmp(now.typed, part, n) == 0 ? "there is more of it"
                                                                                     : "not the same yet");
        return;
    }
    memset(now.typed, 0, sizeof now.typed);
    if (++now.part < PARTS)
        return;
    now.part = 0;
    now.at = AT_DONE;
    now.secs = (int)((now_ms() - began_ms) / 1000u);
    report();
}

/* ---- the test ------------------------------------------------------------------- */

/* Starts it (touchtest.h). */
const char *touchtest_start(bool aim) {
    if (!touch_start())
        return "the touch chip does not answer - /log";
    memset(&now, 0, sizeof now);
    memset(&shown, 0, sizeof shown);
    now.x = now.y = -1;
    armed = false;
    touched_ms = now_ms();
    redraw = true;
    if (touch_learns() && (aim || touch_blind())) {
        now.at = AT_AIM;
        aim_start();
    } else {
        keys_again();
    }
    return NULL;
}

/* It goes on (touchtest.h). */
bool touchtest_on(void) {
    return now.at != AT_NONE;
}

/* Ends it (touchtest.h). */
void touchtest_stop(void) {
    if (now.at != AT_NONE)
        printf("touch: the test is over\n");
    if (now.at == AT_AIM)
        aim_stop();
    now.at = AT_NONE;
}

/* Goes on with it (touchtest.h). */
void touchtest_step(void) {
    if (now.at == AT_NONE)
        return;
    if (now.at == AT_AIM) {
        aim_t aimed = aim_step();
        if (aimed == AIM_GOING)
            return;
        if (aimed == AIM_LEFT) {
            touchtest_stop();
            return;
        }
        touched_ms = now_ms();
        redraw = true;
        armed = false;
        keys_again();
    }
    touch_poll();
    int x, y;
    bool down = touch_at(&x, &y);
    if (!down)
        armed = true;
    down = down && armed;
    if (down)
        touched_ms = now_ms();
    now.x = down ? x : -1;
    now.y = down ? y : -1;
    int got = keys_touch(down, x, y, now_ms());
    if (got)
        key_came(got, x, y);
    now.keys = keys_look();
    if (now_ms() - touched_ms >= QUIET_MS) {
        touchtest_stop();
        return;
    }
    show();
}
