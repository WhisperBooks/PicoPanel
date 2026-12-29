/* whatsnew.h - WHAT IS NEW IN THIS BUILD, for who owns a panel (delivery 112;
   the owner 2026-12-21 10:20: "After an update make the message more detailed
   ... updated system to PicoPanel v x.x.x / [What is new - scrollable if
   needed] / A small changelog of only the latest modifications could be
   displayed"). The panel shows it by itself once new firmware has proved
   itself, under the version, and again under "System", "What's New" (home.c,
   textui.c).

   WRITTEN ANEW WITH EVERY DELIVERY THAT CHANGES WHAT THE PANEL DOES (CLAUDE.md's
   rule, with version.h): only that delivery's changes, not a history; plain
   words for who uses the panel - no file's or function's name; a "- " before
   each, a line each (the page breaks them to the screen's width); ASCII. A
   delivery of notes alone leaves it as it is. */

#ifndef PICOPANEL_WHATSNEW_H
#define PICOPANEL_WHATSNEW_H

/* The words, each line closed by a newline. */
#define PICOPANEL_NEWS \
    "- The first screen says what a reader has paused, as well as what it plays - when the reader tells the " \
    "panel. ReaderTizen does from 1.0.13.\n" \
    "- The screen stays dark while a Samsung TV plays, as for other readers. A touch lights it.\n"

#endif
