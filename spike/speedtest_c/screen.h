/* screen.h - the board's screen for the timing test (notes/spike.md 3.2,
   7). NOT product code. Until delivery 09 this was presto_screen.h.

   Two screens behind the same calls, one per build (CMakeLists.txt):
   - the Presto's (presto_screen.c, SCREEN_PRESTO): a 480 x 480 panel
     that keeps no picture - the chip sends it every frame by PIO and DMA
     from a picture in SRAM;
   - the ResTouch 3.5's (restouch_screen.c, SCREEN_RESTOUCH), for the
     W boards that sit on it: a 480 x 320 ILI9488 that keeps its own
     picture - sent to it over SPI only when it changes.
   Core 1 does all of the screen's work in both, so core 0 is left to the
   WiFi and lwIP as in the test without a screen: what the screen costs
   the sending is what both cores and the DMA share. */

#ifndef SCREEN_H
#define SCREEN_H

#include <stdbool.h>
#include <stdint.h>

/* What the screen does while a timing runs. */
typedef enum {
    /* Nothing sent to the panel, the backlight off. */
    SCREEN_OFF = 0,
    /* One picture; the Presto's panel fed it every frame from SRAM, the
       ResTouch's sent nothing more once it has it. */
    SCREEN_STILL,
    /* The whole picture redrawn by core 1 again and again, as fast as it
       goes (and on the ResTouch, sent over SPI each time). */
    SCREEN_DRAW,
    /* The Presto only: 240 x 240, each pixel shown as 2 x 2; redrawn as
       DRAW. */
    SCREEN_HALF,
    /* How many modes there are. */
    SCREEN_MODES
} screen_mode_t;

/* Lines of text on the screen. */
#define SCREEN_LINES 8
/* Bytes of a line of text, its closing NUL included (30 characters fit
   the screen's width). */
#define SCREEN_LINE_LEN 32

/* Starts the screen: core 1 launched, the panel set up, showing the
   lines given (n of them, up to SCREEN_LINES) in STILL. Returns false
   when it could not (no PIO room, no DMA channel, core 1 not answering)
   - the reason printed. Called once, before the WiFi is started. */
bool screen_start(const char lines[][SCREEN_LINE_LEN], int n);

/* Puts the screen in a mode with the lines given (n of them, up to
   SCREEN_LINES) and waits until core 1 has done it and drawn them, up
   to 2 s. Returns false when core 1 did not answer in time. */
bool screen_show(screen_mode_t mode, const char lines[][SCREEN_LINE_LEN], int n);

/* As screen_show, but WITHOUT WAITING (delivery 16 - a download's
   progress, each second): the ask is left for core 1 and false returned
   when the one before is not done yet (this one then dropped). */
bool screen_post(screen_mode_t mode, const char lines[][SCREEN_LINE_LEN], int n);

/* True when this screen has the mode (the ResTouch has no HALF). */
bool screen_has_mode(screen_mode_t mode);

/* The screen's name and how it is driven, for the board's first lines. */
const char *screen_name(void);

/* Whole pictures drawn by core 1 since the start (DRAW and HALF). */
uint32_t screen_frames_drawn(void);

/* Pictures sent to the panel since the start: the Presto's frames fed
   (every mode but OFF), the ResTouch's whole pictures sent over SPI. */
uint32_t screen_frames_fed(void);

#endif
