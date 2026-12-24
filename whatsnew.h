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
    "- Cards can be swapped between panels. The panel keeps its name and its paired readers. Only the books go " \
    "with the card.\n" \
    "- Pair your readers once more: this update gives the panel a new identity of its own.\n" \
    "- A reader can be paired with no card in.\n" \
    "- A Factory Reset no longer needs a card, and leaves the card as it is.\n"

#endif
