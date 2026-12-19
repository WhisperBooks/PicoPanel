/* SdioCard.h - NO SDIO (delivery 68; rp2040_sdio.h here says why). */

#ifndef NO_SDIO_SDIOCARD_H
#define NO_SDIO_SDIOCARD_H

#include "SDIO/rp2040_sdio.h"

/* Sets an SDIO card up: a panic. Never called - card.c names SPI cards
   alone. */
void sd_sdio_ctor(sd_card_t *sd_card_p);

#endif
