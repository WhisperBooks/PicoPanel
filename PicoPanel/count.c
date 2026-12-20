/* count.c - seconds counted down, with "Cancel" (count.h). NOT product code. */

#include <stdio.h>
#include <string.h>

#include "pico/stdlib.h"

#include "count.h"
#include "screen.h"
#include "touch.h"

/* Colours: wifiui.c's. */
#define C_BACK 0x101D38
/* The rule. */
#define C_ROW 0x1D2C50
/* What is touched. */
#define C_TOUCHED 0x3B5290
/* A button. */
#define C_BUTTON 0x2B3D6B
/* The text. */
#define C_TEXT 0xF7EFDD
/* Text that matters less. */
#define C_DIM 0x9FB0D0
/* The title, the seconds. */
#define C_TITLE 0xFFBE28

/* After "Cancel", a finger still on the panel is waited for this long, in ms. */
#define LIFT_MS 3000u

/* What the picture is made from. */
typedef struct {
    /* What is about to be done. */
    char title[24];
    /* What happens then. */
    char words[120];
    /* count_say's word, in place of the seconds; "" while they are counted. */
    char word[16];
    /* The seconds left. */
    int left;
    /* The panel can be touched: "Cancel" is there. */
    bool can;
    /* "Cancel" is touched. */
    bool hit;
} count_t;

/* What is to be shown, and what the picture shows: core 1 reads the second,
   changed only while screen_ready(). */
static count_t now, shown;

/* A box. */
typedef struct {
    /* Its left top corner, its size. */
    int x, y, w, h;
} box_t;

/* Where "Cancel" is: all of the foot, as "Back" is on the other pages. */
static box_t cancel_box(void) {
    int w, h;
    screen_grab_size(&w, &h);
    bool big = w >= 480;
    int m = big ? 12 : 8, foot_h = big ? 52 : 40;
    return (box_t){m, h - foot_h - (big ? 4 : 6), w - 2 * m, foot_h};
}

/* The picture (screen_paint_fn). */
static void paint(const screen_canvas_t *to) {
    int w, h;
    screen_grab_size(&w, &h);
    bool big = w >= 480;
    const screen_font_t *large = big ? FONT_24 : FONT_16, *small = big ? FONT_16 : FONT_12;
    int m = big ? 12 : 8, pitch = big ? 28 : 20;
    box_t b = cancel_box();
    char text[8];
    screen_box(to, 0, 0, w, h, C_BACK);
    screen_label(to, m, big ? 32 : 22, large, shown.title, C_TITLE);
    screen_box(to, m, big ? 42 : 30, w - 2 * m, big ? 2 : 1, C_ROW);
    /* the seconds, large, in the middle; "in ... seconds" at their sides is left out: the figure says it */
    snprintf(text, sizeof text, "%d", shown.left);
    if (shown.word[0]) {                 /* count_say: it is being done */
        screen_label_mid(to, w / 2, big ? 96 : 74, FONT_24, shown.word, C_TITLE);
        screen_label_words(to, m, big ? 164 : 126, w - 2 * m, pitch, small, shown.words, C_TEXT, 3);
        return;
    }
    screen_label_mid(to, w / 2, big ? 88 : 66, FONT_36, text, C_TITLE);
    screen_label_mid(to, w / 2, big ? 124 : 96, small, shown.left == 1 ? "second" : "seconds", C_DIM);
    screen_label_words(to, m, big ? 164 : 126, w - 2 * m, pitch, small, shown.words, C_TEXT, 3);
    if (shown.can) {
        screen_round(to, b.x, b.y, b.w, b.h, big ? 6 : 4, shown.hit ? C_TOUCHED : C_BUTTON);
        screen_label_mid(to, b.x + b.w / 2, b.y + b.h / 2, small, "Cancel", C_TEXT);
    } else {
        screen_label_mid(to, w / 2, b.y + b.h / 2, small, "No touch here: pull the plug to stop it", C_DIM);
    }
}

/* Draws it when it changed, or was not drawn yet; not when the picture before
   is being drawn. True: it is drawn as it is now. */
static bool show(bool drawn) {
    int w, h;
    if (drawn && memcmp(&now, &shown, sizeof now) == 0)
        return true;
    if (!screen_ready())
        return false;
    screen_grab_size(&w, &h);
    memcpy(&shown, &now, sizeof shown);
    return screen_paint(paint, 0, h);
}

/* Counts (count.h). */
bool count_run(const char *title, const char *words, int seconds, void (*tick)(void)) {
    uint32_t start = to_ms_since_boot(get_absolute_time());
    bool was_down = false, armed = false, hit = false, drawn = false;
    memset(&now, 0, sizeof now);
    snprintf(now.title, sizeof now.title, "%s", title);
    snprintf(now.words, sizeof now.words, "%s", words);
    now.can = touch_start() && !touch_blind();   /* (touch_start: once, and read as often as ever again) */
    printf("count: %s in %d s%s\n", title, seconds,
           now.can ? " - \"Cancel\" is on the screen" : "; no touch to cancel it by");
    for (;;) {
        uint32_t ms = to_ms_since_boot(get_absolute_time());
        int x = 0, y = 0, left = seconds - (int)((ms - start) / 1000u);
        box_t b = cancel_box();
        touch_poll();
        bool down = now.can && touch_at(&x, &y);
        if (!down)
            armed = true;                /* what touched it when it began has left */
        down = down && armed;
        bool on = down && x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h;
        /* "Cancel" is what the finger came down on, nothing once it has left it, and
           counts when it is let go there - or is under the finger at the end */
        if (down && !was_down)
            hit = on;
        else if (down && !on)
            hit = false;
        if ((!down && was_down && hit) || (left <= 0 && hit)) {
            printf("count: %s CANCELLED at the panel with %d s left\n", title, left > 0 ? left : 0);
            for (uint32_t t = ms; touch_at(&x, &y) && to_ms_since_boot(get_absolute_time()) - t < LIFT_MS;) {
                tick();
                touch_poll();
            }
            return false;
        }
        if (left <= 0)
            return true;
        was_down = down;
        now.left = left;
        now.hit = hit;
        drawn = show(drawn) || drawn;    /* (a second's figure not drawn yet does not undo the first picture) */
        tick();
    }
}

/* Says it (count.h). */
void count_say(const char *title, const char *word, const char *words, uint32_t ms, void (*tick)(void)) {
    uint32_t start = to_ms_since_boot(get_absolute_time());
    bool drawn = false;
    memset(&now, 0, sizeof now);
    snprintf(now.title, sizeof now.title, "%s", title);
    snprintf(now.word, sizeof now.word, "%s", word);
    snprintf(now.words, sizeof now.words, "%s", words);
    while (to_ms_since_boot(get_absolute_time()) - start < ms) {
        drawn = show(drawn) || drawn;    /* (when the picture before is drawn) */
        tick();
    }
}
