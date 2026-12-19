/* update.h - new firmware over the WiFi (delivery 85; notes/spike.md 45). NOT
   product code.

   THE FLASH HOLDS TWO COPIES, A and B, and a small table that says where they
   are (tools/partitions.json). The panel runs from one; a new firmware is
   written to the other and started ON TRIAL: it keeps its place only when it
   says so itself (update_confirm), once it is on the network and has served
   for a while. Until then any restart - a crash, the watchdog, a power cut -
   is the old copy's again. All of that is the chip's boot ROM; the new copy
   carries a mark in its header ("try before you buy") which it takes off.

   THE FIRST UPDATE OF A BOARD makes the two copies: it runs from the flash's
   start then, as a .uf2 puts it there on a board with no table. Itself is
   copied to A, the new one to B, and last the table over its own start. A
   .uf2 over USB goes on working after it: the boot ROM puts it into a copy.

   THE IMAGE IS speedtest.bin, whole in PSRAM and looked at before any flash is
   written: this board's, all of it, built from 85 on.

   Nothing of it is in the flash's last three sectors (store.h). */

#ifndef UPDATE_H
#define UPDATE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Bytes of the longest image taken: 2 MB, in PSRAM while it comes in. */
#define UPDATE_MAX (2u * 1024u * 1024u)
/* Bytes of SRAM update_write is given to write from. */
#define UPDATE_SRAM 4096u

/* At the start: which copy runs, and whether on trial. The watchdog is the
   boot ROM's from then until the trial's own is started here. */
void update_start(void);

/* This firmware runs on trial: the next restart is the old one's. */
bool update_trial(void);

/* The trial went well: this copy stays. THE SCREEN MUST BE OFF (store.h). */
bool update_confirm(void);

/* What runs, and what the other copy holds, in words. */
void update_words(char *out, size_t cap);

/* Why no update can be taken now; NULL: it can. */
const char *update_refused(void);

/* Where the image's bytes go as they come in: UPDATE_MAX of them. */
uint8_t *update_room(void);

/* Looks at an image of len bytes in update_room; NULL: good, its build's
   number into build. Else why it is not. */
const char *update_check(uint32_t len, int *build);

/* Writes the image looked at last and restarts into it, on trial. THE SCREEN
   MUST BE OFF; sram is UPDATE_SRAM bytes; tick is called between the parts,
   each a fifth of a second or so (2 s at the worst). Comes back only when it
   could not, with why: this firmware is untouched then. */
const char *update_write(uint8_t *sram, void (*tick)(void));

#endif
