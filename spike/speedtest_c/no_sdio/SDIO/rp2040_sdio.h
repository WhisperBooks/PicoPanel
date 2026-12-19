/* rp2040_sdio.h - NO SDIO (delivery 68). The vendored SD driver can read a
   card by SPI or by SDIO; its SDIO files are after ZuluSCSI-firmware, GPL 3
   (licenses/README.md), and PicoPanel reads its cards by SPI. They are not
   in lib/ any more: these are the names the rest of the driver asks for,
   written new, and nothing else. */

#ifndef NO_SDIO_RP2040_SDIO_H
#define NO_SDIO_RP2040_SDIO_H

#include <stdbool.h>
#include <stdint.h>

/* The driver's card (sd_card.h). */
typedef struct sd_card_t sd_card_t;

/* An SDIO card's state: only what dma_interrupts.c reads of it. */
typedef struct {
    /* The DMA channel an SDIO card would have. */
    int SDIO_DMA_CHB;
} sd_sdio_if_state_t;

/* An SDIO card's interrupt: nothing. Never called - no card is SDIO. */
void sdio_irq_handler(sd_card_t *sd_card_p);

/* An SDIO card's status: always false. Never called. */
bool rp2040_sdio_get_sd_status(sd_card_t *sd_card_p, uint8_t response[64]);

#endif
