/* library.h - the card's books on the panel (delivery 103; notes/spike.md 59;
   the owner 2026-12-20 20:37: "Library menu item that contains a scrolling
   list[s] the books on the SD alphabetically. Using one of these can then open
   a sub-screen with book details and a back button"). NOT product code.

   THE LIST: the catalogue's books (catalog.h) by their names as shown - their
   files' without ".epub" and the like, a '_' as a blank -, any case, five on a
   screen. It SCROLLS under the finger, a row at a time,
   and by its two arrows, a screen less a row at a time; where it stands is at
   the title's right ("6-10 of 37"). A book touched and let go - not dragged -
   opens ITS PAGE: its name whole, what it is (by its name's end, as the reader
   knows it), its size, when its file was changed, the folder it is in ("root": in none); "Back"
   leads to the list where it stood.

   WHAT THE CATALOGUE KEEPS IS ALL THERE IS TO SHOW: a path, a size, a date. No
   title or author from inside the book - nothing on the panel opens an .epub.

   Each row scrolled asks the catalogue once, and SQLite then looks at every
   book (no index of names): the main loop waits for it. The screen is dark
   while a reader is sent a book, so this is asked when nothing is streamed -
   or for the 20 s a touch lights the screen while one is.

   The home screen (home.c) puts it on over "Settings" and takes it off; while
   it is on and lit, home_step calls library_step. wifiui.c's pattern: `now`,
   `shown`, screen_paint. Core 0, the main loop. */

#ifndef LIBRARY_H
#define LIBRARY_H

#include <stdbool.h>

/* Puts it on: the list from its top. Drawn whole by the next step. */
void library_open(void);

/* Another had the screen, or it was dark: drawn whole by the next step, as it
   stood. */
void library_redraw(void);

/* Each time round the main loop while it is on and lit. down: the panel is
   touched (and the touch is not the one that lit the screen or opened this),
   at x, y of the picture. False: "Back" was touched on the list - it is left. */
bool library_step(bool down, int x, int y);

#endif
