/* aim.c - the foils calibrated (aim.h). NOT product code. */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pico/stdlib.h"

#include "aim.h"
#include "screen.h"
#include "store.h"
#include "touch.h"

/* Nothing touched for this long: given up, in ms. */
#define QUIET_MS 120000u
/* Colours. */
#define C_BACK 0x101D38
/* The text. */
#define C_TEXT 0xF7EFDD
/* The cross. */
#define C_HIT 0xFFBE28
/* Words of what went wrong. */
#define C_BAD 0xFF6B6B
/* Text that matters less. */
#define C_DIM 0x9FB0D0
/* The middle of a place touched. */
#define C_DOT 0xFFFFFF
/* Readings of a cross kept: a second and more. */
#define AIM_READINGS 160
/* The fewest that will do. */
#define AIM_LEAST 6
/* How far apart the middle ones may lie, of 4096. */
#define AIM_APART 120
/* The proof may be this far off, in pixels. */
#define PROVE_OFF 12
/* A touch counts when the last ended this long ago, in ms (delivery 90): foils
   let go touch once more on the way - the owner's first try 2026-12-20, one
   touch taken for crosses 1 and 2 within a second. */
#define AIM_PAUSE_MS 400u

/* What the picture shows: core 1 reads a copy, changed only while
   screen_ready(). */
typedef struct {
    /* The cross shown, TOUCH_AIMS: the one that proves them. */
    int cross;
    /* Words of what went wrong ("" : nothing). */
    char words[SCREEN_LINE_LEN];
    /* Where the pen is at the proof, -1: not on the panel. */
    int x, y;
} shown_t;

/* What it is at. */
static shown_t now;
/* What the picture shows. */
static shown_t shown;
/* The picture is to be drawn whatever it shows. */
static bool redraw;
/* When something was last touched, in ms. */
static uint32_t touched_ms;
/* It was touched at the last look; the touch it began with has ended, and the
   one before is AIM_PAUSE_MS ago. */
static bool was_down, armed;
/* When the last touch ended, in ms. */
static uint32_t ended_ms;
/* The crosses' places as touched, in the panel's numbers. */
static int aimed[TOUCH_AIMS][2];
/* The readings of the cross being touched. */
static int16_t reading[AIM_READINGS][2];
/* How many. */
static int readings;
/* The calibration from before, and whether there was one. */
static int32_t before[STORE_TOUCH];
/* As said. */
static bool had;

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

/* It (screen_paint_fn). */
static void paint(const screen_canvas_t *to) {
    int w, h, x, y;
    screen_grab_size(&w, &h);
    bool big = w >= 480;
    int u = big ? 2 : 1;
    screen_box(to, 0, 0, w, h, C_BACK);
    cross_place(shown.cross, &x, &y);
    screen_box(to, x - 12 * u, y - u / 2, 24 * u + 1, u, C_HIT);
    screen_box(to, x - u / 2, y - 12 * u, u, 24 * u + 1, C_HIT);
    const screen_font_t *large = big ? FONT_24 : FONT_16, *small = big ? FONT_16 : FONT_12;
    char line[SCREEN_LINE_LEN];
    screen_label_mid(to, w / 2, h / 4 + 8 * u, large, "Touch the middle of the cross", C_TEXT);
    screen_label_mid(to, w / 2, h / 4 + 22 * u, small, "with a nail, or a pen's cap", C_DIM);
    if (shown.cross == TOUCH_AIMS)
        snprintf(line, sizeof line, "the last: to prove it");
    else
        snprintf(line, sizeof line, "%d of %d", shown.cross + 1, TOUCH_AIMS + 1);
    screen_label_mid(to, w / 2, h / 4 + 40 * u, small, line, C_TEXT);
    screen_label_mid(to, w / 2, h / 4 + 56 * u, small, shown.words, C_BAD);
    if (shown.x >= 0)
        screen_box(to, shown.x - 2, shown.y - 2, 5, 5, C_DOT);
}

/* ---- the sums ----------------------------------------------------------------- */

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

/* The calibration as it was before. */
static void undo(void) {
    if (had)
        store_set_touch(before);
    else
        store_no_touch();
}

/* From the first cross. words: why. */
static void again(const char *words) {
    undo();                              /* a wrong one is not to be kept with the next thing that is */
    now.cross = 0;
    snprintf(now.words, sizeof now.words, "%s", words);
}

/* A cross was touched and let go: true when all is proved. */
static bool touched(void) {
    int x = 0, y = 0;
    bool steady = readings >= AIM_LEAST && middle_of(0, &x) && middle_of(1, &y);
    if (!steady) {
        snprintf(now.words, sizeof now.words, "%s",
                 readings < AIM_LEAST ? "a little longer, please" : "it slid - once more");
        return false;
    }
    now.words[0] = '\0';
    if (now.cross < TOUCH_AIMS) {
        int want[TOUCH_AIMS][2], worst = 0;
        char last[150];
        aimed[now.cross][0] = x;
        aimed[now.cross][1] = y;
        touch_trail(last, sizeof last);
        printf("touch: cross %d touched at %d, %d of 4096\n", now.cross + 1, x, y);
        printf("touch: its last readings: %s\n", last);
        if (++now.cross < TOUCH_AIMS)
            return false;
        for (int i = 0; i < TOUCH_AIMS; i++)
            cross_place(i, &want[i][0], &want[i][1]);
        if (!touch_learn((const int (*)[2])aimed, (const int (*)[2])want, TOUCH_AIMS, &worst)) {
            printf("touch: the crosses do not fit one another - %d pixels off\n", worst);
            again("one was off - from the first");
        } else {
            printf("touch: the crosses fit one another within %d pixels\n", worst);
        }
        return false;
    }
    /* the proof: the middle of its readings, as the crosses', in pixels. Until
       delivery 90 it was the last reading (touch_at), after the pen had gone:
       what the foils said as they parted - the corner, twice (2026-12-20). */
    int px = 0, py = 0, wx, wy;
    (void)touch_map(x, y, &px, &py);
    cross_place(TOUCH_AIMS, &wx, &wy);
    int dx = px - wx, dy = py - wy;
    char last[150];
    touch_trail(last, sizeof last);
    printf("touch: the proof is %d, %d pixels off\n", dx, dy);
    printf("touch: its last readings: %s\n", last);
    if (dx * dx + dy * dy > PROVE_OFF * PROVE_OFF) {
        again("that was off - from the first");
        return false;
    }
    screen_show(SCREEN_OFF, NULL, 0);    /* the flash is written: dark meanwhile (store.h) */
    bool ok = store_save(false);
    printf(ok ? "touch: the calibration is kept in the board's flash\n"
              : "touch: THE CALIBRATION COULD NOT BE KEPT - it is good until a restart\n");
    return true;
}

/* ---- what the others call ------------------------------------------------------- */

/* Begins (aim.h). */
void aim_start(void) {
    memset(&now, 0, sizeof now);
    now.x = now.y = -1;
    had = store_touch(before);
    redraw = true;
    was_down = armed = false;
    readings = 0;
    touched_ms = ended_ms = now_ms();
}

/* Given up (aim.h). */
void aim_stop(void) {
    undo();
}

/* Goes on (aim.h). */
aim_t aim_step(void) {
    touch_poll();
    int x, y, rx, ry;
    bool down = touch_raw(&rx, &ry);
    if (!down && now_ms() - ended_ms >= AIM_PAUSE_MS)
        armed = true;
    down = down && armed;
    (void)touch_at(&x, &y);
    if (down) {
        touched_ms = now_ms();
        if (!was_down)
            readings = 0;
        if (readings < AIM_READINGS) {
            reading[readings][0] = (int16_t)rx;
            reading[readings][1] = (int16_t)ry;
            readings++;
        }
        if (now.cross == TOUCH_AIMS) {
            now.x = x;
            now.y = y;
        }
    } else if (was_down) {
        now.x = now.y = -1;
        armed = false;                   /* the next one: after a pause, and from untouched */
        ended_ms = now_ms();
        if (touched())
            return AIM_DONE;
    }
    was_down = down;
    if (now_ms() - touched_ms >= QUIET_MS) {
        undo();
        return AIM_LEFT;
    }
    if ((redraw || memcmp(&now, &shown, sizeof now) != 0) && screen_ready()) {
        int w, h;
        screen_grab_size(&w, &h);
        memcpy(&shown, &now, sizeof shown);
        redraw = !screen_paint(paint, 0, h);
    }
    return AIM_GOING;
}
