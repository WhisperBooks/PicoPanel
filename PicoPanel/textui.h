/* textui.h - A PAGE OF TEXT TO SCROLL THROUGH (delivery 112): a license's own
   words ("System", "Licenses" - the owner 2026-12-20 20:58, "this will allow
   license complicance"; 2026-12-21 10:20, "Licenses - add them to the button - a
   submenu if needed"), and what is new after an update (10:20: "updated system
   to PicoPanel v x.x.x / [What is new - scrollable if needed]"). NOT product
   code.

   THE TEXT IS WHERE IT LIES, in the firmware's flash: up to TEXTUI_PARTS pieces
   shown one after another (a notice, then the license it names - which three
   others name too, and is there once), never copied. A license is 78 KB at the
   most; what is kept of where the page stands is one place in it.

   ITS LINES AS THEY WERE WRITTEN, each broken again where it is wider than the
   screen - at a blank where there is one, its words whole. Nothing is joined
   and nothing left out: a blank at a line's beginning stays (what is set in
   from the margin stays so), a tab is a blank. What the font has no letter for
   (it has ASCII's) is a "?", once for a letter of several bytes.

   IT SCROLLS under the finger, a line at a time; by its two arrows a screen
   less a line - and on for as long as one is held; a bar at the right says
   where it stands. "Back" leaves it.

   The home screen (home.c) puts it on and takes it off, and is what turns the
   screen off and on; while it is on and lit, home_step calls textui_step.
   wifiui.c's pattern: `now`, `shown`, screen_paint. Core 0, the main loop. */

#ifndef TEXTUI_H
#define TEXTUI_H

#include <stdbool.h>
#include <stdint.h>

/* Pieces of a text at most. */
#define TEXTUI_PARTS 4

/* A piece: where it is - for as long as the page is on; in flash - and its
   bytes (no closing NUL is looked for). */
typedef struct {
    /* As said. */
    const char *text;
    /* As said. */
    uint32_t len;
} textui_part_t;

/* Puts it on, from its top: the title (kept where it lies too), n pieces (the
   first TEXTUI_PARTS of them). Drawn whole by the next step. */
void textui_open(const char *title, const textui_part_t *parts, int n);

/* Another had the screen, or it was dark: drawn whole by the next step, where
   it stood. */
void textui_redraw(void);

/* Each time round the main loop while it is on and lit. down: the panel is
   touched (and the touch is not the one that lit the screen or opened this),
   at x, y of the picture. False: "Back" was touched - it is left. */
bool textui_step(bool down, int x, int y);

#endif
