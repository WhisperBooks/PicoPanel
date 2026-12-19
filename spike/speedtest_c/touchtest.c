/* touchtest.c - the touch panel and the keyboard tried out (touchtest.h). NOT
   product code. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pico/stdlib.h"

#include "touchtest.h"
#include "touch.h"
#include "keys.h"
#include "screen.h"
#include "store.h"

/* Nothing touched for this long: the test ends, in ms. */
#define QUIET_MS 120000u
/* Colours. */
#define C_BACK 0x101D38
/* The text. */
#define C_TEXT 0xF7EFDD
/* The cross to touch, the cursor. */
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
    /* The crosses. */
    AT_AIM,
    /* The cross that proves them. */
    AT_PROVE,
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
/* Readings of a cross kept: a second and more. */
#define AIM_READINGS 160
/* The fewest that will do. */
#define AIM_LEAST 6
/* How far apart the middle ones may lie, of 4096. */
#define AIM_APART 120
/* The proof may be this far off, in pixels. */
#define PROVE_OFF 12

/* WHAT THE PICTURE SHOWS. Core 1 reads it while it draws: changed on core 0
   only while screen_ready() (a copy of `now` below). */
typedef struct {
    /* Where the test is. */
    at_t at;
    /* The cross shown (0 - ). */
    int cross;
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
/* It was touched at the last look. */
static bool was_down;
/* The crosses' places as touched, in the panel's numbers. */
static int aimed[TOUCH_AIMS][2];
/* The readings of the cross being touched. */
static int16_t reading[AIM_READINGS][2];
/* How many. */
static int readings;
/* How far each press was from the middle of the key wanted, in pixels. */
static int16_t off_x[PRESSES_MAX], off_y[PRESSES_MAX];
/* How many. */
static int measured;

/* ms since the start. */
static uint32_t now_ms(void) {
    return to_ms_since_boot(get_absolute_time());
}

/* Where cross i is: the corners, a tenth in, and the proof - not in their
   middle, where any fit is at its best. */
static void cross_place(int i, int *x, int *y) {
    int w, h;
    screen_grab_size(&w, &h);
    *x = i >= TOUCH_AIMS ? w * 2 / 3 : i == 1 || i == 2 ? w - w / 10 : w / 10;
    *y = i >= TOUCH_AIMS ? h * 2 / 3 : i >= 2 ? h - h / 10 : h / 10;
}

/* ---- the picture (core 1) --------------------------------------------------- */

/* The crosses' picture. */
static void paint_aim(const screen_canvas_t *to, int h, bool big) {
    int x, y, w = to->w, u = big ? 2 : 1;
    cross_place(shown.at == AT_PROVE ? TOUCH_AIMS : shown.cross, &x, &y);
    screen_box(to, x - 12 * u, y - u / 2, 24 * u + 1, u, C_HIT);
    screen_box(to, x - u / 2, y - 12 * u, u, 24 * u + 1, C_HIT);
    const screen_font_t *large = big ? FONT_24 : FONT_16, *small = big ? FONT_16 : FONT_12;
    char line[SCREEN_LINE_LEN];
    screen_label_mid(to, w / 2, h / 4 + 8 * u, large, "Touch the middle of the cross", C_TEXT);
    screen_label_mid(to, w / 2, h / 4 + 22 * u, small, "with a nail, or a pen's cap", C_DIM);
    if (shown.at == AT_PROVE)
        snprintf(line, sizeof line, "the last: to prove it");
    else
        snprintf(line, sizeof line, "%d of %d", shown.cross + 1, TOUCH_AIMS + 1);
    screen_label_mid(to, w / 2, h / 4 + 40 * u, small, line, C_TEXT);
    screen_label_mid(to, w / 2, h / 4 + 56 * u, small, shown.words, C_BAD);
}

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
    if (shown.at == AT_AIM || shown.at == AT_PROVE) {
        paint_aim(to, h, big);
    } else {
        paint_field(to, big);
        keys_paint(to, &shown.keys);
    }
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
    bool all = redraw || now.at != shown.at || now.at == AT_AIM || now.at == AT_PROVE;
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

/* ---- the crosses ------------------------------------------------------------- */

/* Two numbers compared, for qsort. */
static int by_size(const void *a, const void *b) {
    return *(const int16_t *)a - *(const int16_t *)b;
}

/* The middle of the readings of one touch, for one of the two numbers. False
   when they lie too far apart: the pen slid. */
static bool middle_of(int which, int *out) {
    static int16_t v[AIM_READINGS];
    int from = readings / 4, n = readings - from;   /* the first ones: the pen still landing */
    for (int i = 0; i < n; i++)
        v[i] = reading[from + i][which];
    qsort(v, (size_t)n, sizeof v[0], by_size);
    *out = v[n / 2];
    return v[n * 7 / 8] - v[n / 8] <= AIM_APART;
}

/* The crosses from the first. words: why. */
static void aim_again(const char *words) {
    now.at = AT_AIM;
    now.cross = 0;
    snprintf(now.words, sizeof now.words, "%s", words);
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

/* The calibration kept: the flash written, the screen dark meanwhile. */
static void keep(void) {
    screen_show(SCREEN_OFF, NULL, 0);
    bool ok = store_save(false);
    printf(ok ? "touch: the calibration is kept in the board's flash\n"
              : "touch: THE CALIBRATION COULD NOT BE KEPT - it is good until a restart\n");
    redraw = true;
}

/* A cross was touched and let go. */
static void aim_done(void) {
    int x = 0, y = 0;
    bool steady = readings >= AIM_LEAST && middle_of(0, &x) && middle_of(1, &y);
    if (!steady) {
        snprintf(now.words, sizeof now.words, "%s",
                 readings < AIM_LEAST ? "a little longer, please" : "it slid - once more");
        return;
    }
    now.words[0] = '\0';
    int want[TOUCH_AIMS][2];
    if (now.at == AT_AIM) {
        aimed[now.cross][0] = x;
        aimed[now.cross][1] = y;
        printf("touch: cross %d touched at %d, %d of 4096\n", now.cross + 1, x, y);
        if (++now.cross < TOUCH_AIMS)
            return;
        int worst = 0;
        for (int i = 0; i < TOUCH_AIMS; i++)
            cross_place(i, &want[i][0], &want[i][1]);
        if (!touch_learn((const int (*)[2])aimed, (const int (*)[2])want, TOUCH_AIMS, &worst)) {
            printf("touch: the crosses do not fit one another - %d pixels off\n", worst);
            aim_again("one was off - from the first");
            return;
        }
        printf("touch: the crosses fit one another within %d pixels\n", worst);
        now.at = AT_PROVE;
        return;
    }
    /* the proof: the same readings as pixels */
    int px, py, wx, wy;
    touch_at(&px, &py);
    cross_place(TOUCH_AIMS, &wx, &wy);
    int dx = px - wx, dy = py - wy;
    printf("touch: the proof is %d, %d pixels off\n", dx, dy);
    if (dx * dx + dy * dy > PROVE_OFF * PROVE_OFF) {
        aim_again("that was off - from the first");
        return;
    }
    keep();
    keys_again();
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
    if (got != want)
        printf("touch: '%c' wanted, '%c' came, at %d, %d - %d, %d off\n", want, got, x, y, x - mx, y - my);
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
    was_down = false;
    readings = 0;
    touched_ms = now_ms();
    redraw = true;
    keys_start("Next", !touch_learns());
    if (touch_learns() && (aim || touch_blind()))
        aim_again("");
    else
        keys_again();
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
    now.at = AT_NONE;
}

/* Goes on with it (touchtest.h). */
void touchtest_step(void) {
    if (now.at == AT_NONE)
        return;
    touch_poll();
    bool aiming = now.at == AT_AIM || now.at == AT_PROVE;
    int x, y, rx, ry;
    bool down = touch_raw(&rx, &ry);
    bool placed = touch_at(&x, &y);
    if (down) {
        touched_ms = now_ms();
        if (!was_down)
            readings = 0;
        if (aiming && readings < AIM_READINGS) {
            reading[readings][0] = (int16_t)rx;
            reading[readings][1] = (int16_t)ry;
            readings++;
        }
        bool dot = placed && now.at != AT_AIM;   /* the calibration before is not to be seen at work */
        now.x = dot ? x : -1;
        now.y = dot ? y : -1;
    } else if (was_down) {
        now.x = now.y = -1;
        if (aiming)
            aim_done();
    }
    if (!aiming) {
        int got = keys_touch(down && placed, x, y, now_ms());
        if (got)
            key_came(got, x, y);
        now.keys = keys_look();
    }
    was_down = down;
    if (now_ms() - touched_ms >= QUIET_MS) {
        touchtest_stop();
        return;
    }
    show();
}
