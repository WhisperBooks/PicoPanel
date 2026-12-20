/* presto_screen.h - the Presto's screen for the timing test
   (notes/spike.md 3.2). NOT product code.

   The 480 x 480 panel (ST7701) keeps no picture of its own: the chip
   sends it every frame, by PIO and DMA from a framebuffer, whatever is
   on it. Core 1 does all of it - the panel's setup, the interrupts that
   feed it, and the drawing - so core 0 is left to the WiFi and lwIP as
   in the test without a screen. What the screen then costs the sending
   is the memory both cores and the DMA share: the SRAM that holds the
   picture (delivery 07 - in PSRAM it smeared, notes/spike.md 7), and,
   since the picture leaves little SRAM, lwIP's buffers moved to PSRAM
   (lwipopts.h) on the bus the flash is on.

   Only built for pimoroni_presto (CMakeLists.txt); the modes are named
   here for every board. */

#ifndef PRESTO_SCREEN_H
#define PRESTO_SCREEN_H

#include <stdbool.h>
#include <stdint.h>

/* What the screen does while a timing runs. */
typedef enum {
    /* Not fed: PIO and DMA stopped, the backlight off. */
    SCREEN_OFF = 0,
    /* 480 x 480 from SRAM, fed every frame; the picture drawn once. */
    SCREEN_STILL,
    /* 480 x 480 from SRAM, fed every frame; the whole picture redrawn
       by core 1 again and again, as fast as it goes. */
    SCREEN_DRAW,
    /* 240 x 240 from SRAM, each pixel shown as 2 x 2; redrawn as DRAW. */
    SCREEN_HALF,
    /* How many modes there are. */
    SCREEN_MODES
} screen_mode_t;

/* Lines of text on the screen. */
#define SCREEN_LINES 8
/* Bytes of a line of text, its closing NUL included (30 characters fit
   the screen's width). */
#define SCREEN_LINE_LEN 32

/* Starts the screen: core 1 launched, the panel set up, fed in STILL
   with the lines given (n of them, up to SCREEN_LINES). Returns false
   when it could not (no PIO room, no DMA channel, core 1 not answering) - the
   reason printed. Called once, before the WiFi is started. */
bool screen_start(const char lines[][SCREEN_LINE_LEN], int n);

/* Puts the screen in a mode with the lines given (n of them, up to
   SCREEN_LINES) and waits until core 1 has done it and drawn them, up
   to 2 s. Returns false when core 1 did not answer in time. */
bool screen_show(screen_mode_t mode, const char lines[][SCREEN_LINE_LEN], int n);

/* Whole pictures drawn by core 1 since the start (DRAW and HALF). */
uint32_t screen_frames_drawn(void);

/* Frames sent to the panel since the start (every mode but OFF). */
uint32_t screen_frames_fed(void);

#endif
