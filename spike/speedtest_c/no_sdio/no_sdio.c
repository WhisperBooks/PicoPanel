/* no_sdio.c - the SDIO half of the vendored SD driver, left out (delivery
   68; SDIO/rp2040_sdio.h says why). */

#include "pico.h"

#include "SDIO/SdioCard.h"

/* Never called (SDIO/rp2040_sdio.h). */
void sdio_irq_handler(sd_card_t *sd_card_p) {
    (void)sd_card_p;
}

/* Never called (SDIO/rp2040_sdio.h). */
bool rp2040_sdio_get_sd_status(sd_card_t *sd_card_p, uint8_t response[64]) {
    (void)sd_card_p;
    (void)response;
    return false;
}

/* Never called (SDIO/SdioCard.h): were a card named as SDIO, the crash
   handler would say so in /log. */
void sd_sdio_ctor(sd_card_t *sd_card_p) {
    (void)sd_card_p;
    panic("an SDIO card, and no SDIO in this build");
}
