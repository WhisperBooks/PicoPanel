/* presto_screen.c - the Presto's screen for the timing test
   (screen.h; notes/spike.md 3.2, 7). NOT product code.

   The panel's setup, its timing and the way it is fed are Pimoroni's
   ST7701 driver (the presto repository's drivers/st7701/st7701.cpp, C++),
   written again here in C without its 8-bit palette mode, its rotation
   by 180 degrees and PicoGraphics: the commands, the timing words and the
   DMA chain are the same. What is new: the feed stopped and started
   again (the modes), a half-size picture in SRAM, and the drawing. The
   panel's reset line (GPIO 44) is not driven - Pimoroni's driver leaves
   it alone too. Pimoroni's licence for what is theirs:

   MIT License

   Copyright (c) 2024 Pimoroni Ltd

   Permission is hereby granted, free of charge, to any person obtaining a copy
   of this software and associated documentation files (the "Software"), to deal
   in the Software without restriction, including without limitation the rights
   to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
   copies of the Software, and to permit persons to whom the Software is
   furnished to do so, subject to the following conditions:

   The above copyright notice and this permission notice shall be included in all
   copies or substantial portions of the Software.

   THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
   IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
   FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
   AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
   LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
   OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
   SOFTWARE.

   HOW IT IS FED. Two state machines of PIO 1: the timing machine makes
   the pixel clock and the sync lines from words the CPU gives it (an
   interrupt whenever its FIFO has room), and raises irq 4 at each line's
   start for the pixel machine, irq 0 for the CPU to point the DMA at the
   next line and irq 1 at the frame's end. The pixel machine takes a line
   of pixels from DMA. One DMA channel moves a line; when it ends, a second
   one writes the next line's address (next_line) into the first one's
   trigger - a null address stops the chain. All the interrupts are core
   1's, and in SRAM, so the flash is never waited for in them. */

#include <stdio.h>
#include <string.h>

#include "pico/stdlib.h"
#include "pico/multicore.h"
#include "pico/flash.h"
#include "hardware/clocks.h"
#include "hardware/dma.h"
#include "hardware/irq.h"
#include "hardware/pio.h"
#include "hardware/pwm.h"
#include "hardware/spi.h"
#include "hardware/sync.h"

#include "screen.h"
#if CARD
#include "card.h"
#endif

/* 1 in the Presto's build since delivery 12 (CMakeLists.txt): lwIP's
   buffers in SRAM, so the picture is only 240 x 240 - every mode feeds
   half's size. 0: the 480 x 480 picture, lwIP in PSRAM (deliveries 07 -
   11, a third slower). */
#ifndef PRESTO_LWIP_SRAM
#define PRESTO_LWIP_SRAM 0
#endif
#include "presto_st7701.pio.h"
#include "font8x8.h"
#include "splash_presto.h"

/* The panel's width in pixels. */
#define PANEL_W 480
/* The panel's height in pixels. */
#define PANEL_H 480
/* The half-size picture's width (each pixel shown twice across). */
#define HALF_W 240
/* The half-size picture's height (each line shown twice). */
#define HALF_H 240

/* The vertical timing, in lines (Pimoroni's): the sync pulse. */
#define TIMING_V_PULSE   8
/* The line after the back porch: the picture's first. */
#define TIMING_V_BACK    (5 + TIMING_V_PULSE)
/* The line after the picture. */
#define TIMING_V_DISPLAY (PANEL_H + TIMING_V_BACK)
/* The lines of a whole frame, front porch included. */
#define TIMING_V_FRONT   (5 + TIMING_V_DISPLAY)
/* The horizontal timing, in pixel clocks (Pimoroni's): the front porch. */
#define TIMING_H_FRONT   4u
/* The sync pulse. */
#define TIMING_H_PULSE   16u
/* The back porch. */
#define TIMING_H_BACK    30u
/* The pixels of a line. */
#define TIMING_H_DISPLAY 480u

/* The fastest the timing machine may be clocked (Pimoroni's): the pixel
   clock is half of it. */
#define MAX_PIO_HZ (34u * 1000u * 1000u)

/* The PIO block that feeds the panel. */
#define FEED_PIO pio1
/* The SPI that sets the panel up (9-bit words: a command/data bit, then
   a byte). */
#define LCD_SPI spi1
/* That SPI's speed (Pimoroni's). */
#define LCD_SPI_HZ (8u * 1000u * 1000u)
/* The backlight PWM's top value: full brightness, on all the time. */
#define BACKLIGHT_TOP 10000u
/* Its frequency, in Hz (delivery 88). The backlight's driver is an AP3031, and
   the PWM is on its CTRL pin: by its data sheet it is switched off and started
   again softly with each pulse below 1 kHz, and above that only held in
   standby - at Pimoroni's 24 kHz (150 MHz by 6201) the owner's panel was as
   bright with the pulse 3 % of the time as all of it (2026-12-19, /brightness/30,
   /10 and /1), and others' are too (Pimoroni's forum, "Presto - Control display
   brightness"). 114 Hz is what pull request 83 to pimoroni/presto uses, said
   there to dim from none to all. Not below 59: the divider ends at 256. */
#define BACKLIGHT_HZ 114u
/* The level the percents count up from (delivery 89): a little over the
   shortest pulse that lights this backlight - on the owner's panel 103 (N 2 of
   delivery 88's curve, 90 us) was dark and 108 (N 3, 95 us) showed a picture
   (2026-12-20 00:32). The rest over it is for a colder chip or a lower supply. */
#define BACKLIGHT_LOW 120u

/* The panel's first data line: D0 - D15 carry RGB565, D16 and D17 (the
   lowest bits of blue and red at 18 bits a pixel) are held low. */
#define PIN_D0      PRESTO_LCD_D0_PIN
/* HSYNC; VSYNC, DE and the pixel clock follow it (20, 21, 22). */
#define PIN_HSYNC   PRESTO_LCD_HSYNC_PIN
/* Data enable: the pixel machine's side-set. */
#define PIN_DE      PRESTO_LCD_DE_PIN
/* The pixel clock: the timing machine's side-set. */
#define PIN_DOTCLK  PRESTO_LCD_DOT_CLK_PIN
/* The setup SPI's clock. */
#define PIN_LCD_CLK PRESTO_LCD_CLK_PIN
/* The setup SPI's data. */
#define PIN_LCD_DAT PRESTO_LCD_DAT_PIN
/* The setup SPI's chip select, driven by hand. */
#define PIN_LCD_CS  PRESTO_LCD_CS_PIN
/* The backlight, by PWM. */
#define PIN_BACKLIGHT PRESTO_BACKLIGHT_PIN

/* A colour (8 bits each of red, green, blue) as RGB565. */
#define RGB565(r, g, b) ((((r) & 0xF8u) << 8) | (((g) & 0xFCu) << 3) | ((b) >> 3))
/* A colour as the feed wants it in the picture: RGB565 with its two bytes
   swapped (the DMA swaps them back and the pixel machine reverses the
   bits, so D0 gets red's top bit). */
#define COLOUR(r, g, b) ((uint16_t)((RGB565(r, g, b) >> 8) | ((RGB565(r, g, b) & 0xFFu) << 8)))
/* Black. */
#define BLACK COLOUR(0u, 0u, 0u)
/* White: the text. */
#define WHITE COLOUR(255u, 255u, 255u)

/* The band's colours in DRAW and HALF, one a picture in turn (those of
   spike/speedtest.py). */
static const uint16_t band_colours[4] = {
    COLOUR(200u, 40u, 40u), COLOUR(40u, 200u, 40u),
    COLOUR(40u, 80u, 220u), COLOUR(220u, 180u, 30u),
};

/* The picture, in SRAM (450 KB of the 512): the full size, or the half
   size in its first 112.5 KB. Not in PSRAM: delivery 06 fed it from
   there and the panel smeared - PSRAM, sharing its bus with the flash
   that the code runs from, gave about 20 MB/s where the panel takes 25
   (notes/spike.md 7). Pimoroni keep theirs in SRAM too. */
#if PRESTO_LWIP_SRAM
static uint16_t fb[HALF_W * HALF_H] __attribute__((aligned(4)));
#else
static uint16_t fb[PANEL_W * PANEL_H] __attribute__((aligned(4)));
#endif

/* The timing machine's number in FEED_PIO. */
static uint sm_timing;
/* The pixel machine's number in FEED_PIO. */
static uint sm_pixels;
/* Where the timing program is in FEED_PIO's memory. */
static uint off_timing;
/* Where the pixel program is in FEED_PIO's memory. */
static uint off_pixels;
/* The DMA channel that moves a line to the pixel machine. */
static uint dma_pixels;
/* The DMA channel that starts dma_pixels on the next line. */
static uint dma_next;

/* The timing interrupt's line in the frame (0 - TIMING_V_FRONT - 1). */
static uint16_t timing_row;
/* The timing interrupt's part of the line: 0 front porch, 1 sync, 2 back
   porch, 3 the pixels. */
static uint16_t timing_phase;
/* The next line's address, read by dma_next; NULL ends the frame. */
static uint16_t *volatile next_line;
/* The picture being fed. */
static uint16_t *feed_fb;
/* Its width: PANEL_W or HALF_W. */
static int feed_w;
/* Its height: PANEL_H or HALF_H. */
static int feed_h;
/* 1 when each line of the picture is shown twice (HALF), else 0. */
static int row_shift;
/* The panel's line the DMA is on in this frame. */
static int display_row;
/* The feed is running. */
static bool fed;

/* Frames begun to the panel since the start (by the frame interrupt). */
static volatile uint32_t frames_fed;
/* Whole pictures drawn by core 1 since the start. */
static volatile uint32_t frames_drawn;
/* Times core 1 has gone round its loop (screen.h, delivery 35). */
static volatile uint32_t core1_beats;
/* Where core 1 is (CORE1_AT_*), kept over a watchdog restart. */
static volatile uint32_t __uninitialized_ram(core1_at);

/* What core 0 asked for last: the mode. */
static volatile screen_mode_t asked_mode;
/* What core 0 asked for last: the lines. */
static char asked_lines[SCREEN_LINES][SCREEN_LINE_LEN];
/* What core 0 asked for last: how many lines. */
static volatile int asked_n;
/* What core 0 asked for last: the splash instead of lines (delivery
   17). */
static volatile bool asked_splash;
/* The graph set by screen_set_graph, kept on core 0 until an ask. */
static uint8_t staged_bars[SCREEN_GRAPH_MAX];
/* The staged bars' colours (GRAPH_PLAIN ...). */
static uint8_t staged_kinds[SCREEN_GRAPH_MAX];
/* How many bars are staged (0: no graph). */
static int staged_n;
/* The staged labels: the top (left) and the right one. */
static char staged_labels[2][SCREEN_LABEL_LEN];
/* What core 0 asked for last: the graph's bars. */
static uint8_t asked_bars[SCREEN_GRAPH_MAX];
/* What core 0 asked for last: the bars' colours. */
static uint8_t asked_kinds[SCREEN_GRAPH_MAX];
/* What core 0 asked for last: how many bars. */
static volatile int asked_bars_n;
/* What core 0 asked for last: the graph's labels. */
static char asked_labels[2][SCREEN_LABEL_LEN];
/* What core 0 asked for last: a QR code's modules (screen_qr). */
static uint64_t asked_qr[SCREEN_QR_MAX];
/* What core 0 asked for last: its modules a side (0: no code). */
static volatile int asked_qr_size;
/* What core 0 asked for last: who draws it (screen_paint; NULL: nobody). */
static volatile screen_paint_fn asked_paint;
/* What core 0 asked for last: the rows of it to be drawn. */
static volatile int asked_y0, asked_y1;
/* Counts core 0's asks. */
static volatile uint32_t asked_gen;
/* The last ask core 1 has done (mode set, picture drawn). */
static volatile uint32_t done_gen;
/* Core 1 is running the screen. */
static bool started;
/* Why core 1 could not start the screen (NULL when it could). */
static const char *volatile fail_reason;

/* Core 1's own: the mode now. */
static screen_mode_t mode_now = SCREEN_OFF;
/* Core 1's own: the lines shown. */
static char lines_now[SCREEN_LINES][SCREEN_LINE_LEN];
/* Core 1's own: how many lines are shown. */
static int n_now;
/* Core 1's own: the splash is shown, not the lines. */
static bool splash_now;
/* Core 1's own: the graph's bars shown. */
static uint8_t bars_now[SCREEN_GRAPH_MAX];
/* Core 1's own: the bars' colours. */
static uint8_t kinds_now[SCREEN_GRAPH_MAX];
/* Core 1's own: how many (0: no graph). */
static int bars_n_now;
/* Core 1's own: the graph's labels. */
static char labels_now[2][SCREEN_LABEL_LEN];
/* Core 1's own: the QR code's modules. */
static uint64_t qr_now[SCREEN_QR_MAX];
/* Core 1's own: its modules a side (0: no code). */
static int qr_size_now;
/* Core 1's own: who draws the picture (NULL: the lines, the splash or the
   code). */
static screen_paint_fn paint_now;
/* Core 1's own: the rows of it to be drawn. */
static int paint_y0, paint_y1;

/* ---- the feed's interrupts (core 1, in SRAM) ---------------------------- */

/* The timing machine's FIFO has room: it is given the next words - each
   a part of a line (Pimoroni's drive_timing). */
static void __isr __not_in_flash_func(timing_isr)(void) {
    while (!pio_sm_is_tx_fifo_full(FEED_PIO, sm_timing)) {
        uint32_t vsync = timing_row >= TIMING_V_PULSE ? 0x80000000u : 0u;
        uint32_t instr;
        switch (timing_phase) {
        case 0:                          /* front porch: HSYNC high, nop */
            instr = 0x4000B042u | vsync | ((TIMING_H_FRONT - 3u) << 16);
            break;
        case 1:                          /* HSYNC low, nop */
            instr = 0x0000B042u | vsync | ((TIMING_H_PULSE - 3u) << 16);
            break;
        case 2:                          /* back porch: irq 4 starts a line */
            instr = 0x40000000u | vsync | ((TIMING_H_BACK - 3u) << 16);
            if (timing_row >= TIMING_V_BACK && timing_row < TIMING_V_DISPLAY)
                instr |= 0xD004u;
            else
                instr |= 0xB042u;
            break;
        default:                         /* the pixels: irq 1 frame, irq 0 line */
            instr = 0x40000000u | vsync | ((TIMING_H_DISPLAY - 3u) << 16);
            if (timing_row == TIMING_V_DISPLAY)
                instr |= 0xD001u;
            else if (timing_row >= TIMING_V_BACK - 1 && timing_row < TIMING_V_DISPLAY)
                instr |= 0xD000u;
            else
                instr |= 0xB042u;
            if (++timing_row >= TIMING_V_FRONT)
                timing_row = 0;
            break;
        }
        pio_sm_put(FEED_PIO, sm_timing, instr);
        timing_phase = (uint16_t)((timing_phase + 1u) & 3u);
    }
}

/* irq 0: the DMA is pointed at the next line (Pimoroni's start_line_xfer). */
static void __not_in_flash_func(start_line)(void) {
    FEED_PIO->irq = 1u << 0;             /* write 1 to clear */
    ++display_row;
    if (display_row == PANEL_H)
        next_line = NULL;
    else
        next_line = &feed_fb[feed_w * (display_row >> row_shift)];
}

/* irq 1: a new frame - the pixel machine and the DMA started again at the
   picture's top (Pimoroni's start_frame_xfer). */
static void __not_in_flash_func(start_frame)(void) {
    FEED_PIO->irq = 1u << 1;             /* write 1 to clear */
    next_line = NULL;
    dma_channel_abort(dma_pixels);
    dma_channel_wait_for_finish_blocking(dma_pixels);
    pio_sm_set_enabled(FEED_PIO, sm_pixels, false);
    pio_sm_clear_fifos(FEED_PIO, sm_pixels);
    /* Restart, not an exec'd "out": with the FIFO empty that would stall
       for ever (Pimoroni's note); X and Y survive a restart. */
    pio_sm_restart(FEED_PIO, sm_pixels);
    pio_sm_exec(FEED_PIO, sm_pixels, pio_encode_jmp(off_pixels));
    pio_sm_set_enabled(FEED_PIO, sm_pixels, true);
    display_row = 0;
    next_line = feed_fb;
    dma_channel_set_read_addr(dma_pixels, feed_fb, true);
    frames_fed = frames_fed + 1u;
    __sev();
}

/* irq 0 or 1 from the timing machine (Pimoroni's end_of_line_isr). */
static void __isr __not_in_flash_func(line_isr)(void) {
    if (FEED_PIO->irq & 0x2u)
        start_frame();
    else
        start_line();
}

/* ---- the feed started and stopped (core 1) ------------------------------- */

/* Starts feeding the picture of the width given (PANEL_W or HALF_W,
   from fb): both machines set up and started, the DMA set,
   the interrupts on. The first frame is armed by the first irq 1. */
static void feed_start(int width) {
    feed_w = width;
    feed_h = width == PANEL_W ? PANEL_H : HALF_H;
    feed_fb = fb;
    row_shift = width == PANEL_W ? 0 : 1;

    uint32_t div = (clock_get_hz(clk_sys) + MAX_PIO_HZ - 1u) / MAX_PIO_HZ;
    if (width == PANEL_W && (div & 1u))
        div += 1u;                       /* the pixel machine runs at twice */

    pio_sm_config c = st7701_parallel_program_get_default_config(off_pixels);
    sm_config_set_out_pins(&c, PIN_D0, 16);
    sm_config_set_sideset_pins(&c, PIN_DE);
    sm_config_set_fifo_join(&c, PIO_FIFO_JOIN_TX);
    sm_config_set_out_shift(&c, true, true, 32);
    sm_config_set_in_shift(&c, false, false, 32);
    sm_config_set_clkdiv_int_frac8(&c, width == PANEL_W ? div >> 1 : div, 0);
    pio_sm_init(FEED_PIO, sm_pixels, off_pixels, &c);
    pio_sm_exec(FEED_PIO, sm_pixels, pio_encode_out(pio_y, 32));
    pio_sm_put(FEED_PIO, sm_pixels, (uint32_t)(width >> 1) - 1u);
    pio_sm_set_enabled(FEED_PIO, sm_pixels, true);

    c = st7701_timing_program_get_default_config(off_timing);
    sm_config_set_out_pins(&c, PIN_HSYNC, 2);
    sm_config_set_sideset_pins(&c, PIN_DOTCLK);
    sm_config_set_fifo_join(&c, PIO_FIFO_JOIN_TX);
    sm_config_set_out_shift(&c, false, true, 32);
    sm_config_set_clkdiv_int_frac8(&c, div, 0);
    pio_sm_init(FEED_PIO, sm_timing, off_timing, &c);

    dma_channel_config d = dma_channel_get_default_config(dma_pixels);
    channel_config_set_transfer_data_size(&d, DMA_SIZE_32);
    channel_config_set_dreq(&d, pio_get_dreq(FEED_PIO, sm_pixels, true));
    channel_config_set_bswap(&d, true);
    channel_config_set_chain_to(&d, dma_next);
    dma_channel_configure(dma_pixels, &d, &FEED_PIO->txf[sm_pixels], NULL,
                          (uint32_t)width >> 1, false);

    d = dma_channel_get_default_config(dma_next);
    channel_config_set_transfer_data_size(&d, DMA_SIZE_32);
    channel_config_set_read_increment(&d, false);
    dma_channel_configure(dma_next, &d, &dma_hw->ch[dma_pixels].al3_read_addr_trig,
                          &next_line, 1, false);

    timing_row = 0;
    timing_phase = 0;
    display_row = 0;
    next_line = NULL;
    FEED_PIO->irq = (1u << 0) | (1u << 1) | (1u << 4);   /* none left over */
    pio_sm_set_enabled(FEED_PIO, sm_timing, true);

    hw_set_bits(&FEED_PIO->inte1, PIO_INTR_SM0_TXNFULL_BITS << sm_timing);
    hw_set_bits(&FEED_PIO->inte0, PIO_INTR_SM0_BITS | (PIO_INTR_SM0_BITS << 1));
    irq_set_enabled(pio_get_irq_num(FEED_PIO, 1), true);
    irq_set_enabled(pio_get_irq_num(FEED_PIO, 0), true);
    fed = true;
}

/* Stops the feed: the interrupts off, the timing machine stopped, the DMA
   chain ended, the pixel machine stopped. The panel then gets no frames
   (the backlight is turned off first by the caller). */
static void feed_stop(void) {
    irq_set_enabled(pio_get_irq_num(FEED_PIO, 0), false);
    irq_set_enabled(pio_get_irq_num(FEED_PIO, 1), false);
    hw_clear_bits(&FEED_PIO->inte0, PIO_INTR_SM0_BITS | (PIO_INTR_SM0_BITS << 1));
    hw_clear_bits(&FEED_PIO->inte1, PIO_INTR_SM0_TXNFULL_BITS << sm_timing);
    pio_sm_set_enabled(FEED_PIO, sm_timing, false);
    do {                                 /* as Pimoroni's cleanup */
        next_line = NULL;
        dma_channel_abort(dma_pixels);
        sleep_us(10);
    } while (dma_channel_is_busy(dma_pixels) || dma_channel_is_busy(dma_next));
    pio_sm_set_enabled(FEED_PIO, sm_pixels, false);
    pio_sm_clear_fifos(FEED_PIO, sm_pixels);
    pio_sm_clear_fifos(FEED_PIO, sm_timing);
    fed = false;
}

/* Waits until the panel has been sent two more frames, up to 200 ms. */
static void feed_wait_frames(void) {
    uint32_t from = frames_fed;
    absolute_time_t until = make_timeout_time_ms(200);
    while (frames_fed - from < 2u && !time_reached(until))
        sleep_us(500);
}

/* ---- the panel's setup (core 1) ------------------------------------------ */

/* Sends the panel a command and its data bytes (up to 16) on the 9-bit
   SPI: a 0 before the command's byte, a 1 before each data byte. */
static void lcd_command(uint8_t cmd, size_t len, const uint8_t *data) {
    uint16_t words[16];
    uint16_t word = cmd;
    if (len > 16)
        len = 16;
    gpio_put(PIN_LCD_CS, 0);
    spi_write16_blocking(LCD_SPI, &word, 1);
    if (len > 0) {
        for (size_t i = 0; i < len; i++)
            words[i] = (uint16_t)(0x100u | data[i]);
        spi_write16_blocking(LCD_SPI, words, len);
    }
    gpio_put(PIN_LCD_CS, 1);
}

/* Sends a command with no data. */
static void lcd_command0(uint8_t cmd) {
    lcd_command(cmd, 0, NULL);
}

/* Selects which of the panel's command 2 banks answer: 0x10 BK0, 0x11
   BK1, 0x13 BK3, 0x00 none. */
static void lcd_bank(uint8_t bank) {
    const uint8_t data[5] = {0x77, 0x01, 0x00, 0x00, bank};
    lcd_command(0xFF, sizeof data, data);
}

/* The backlight's PWM level when lit (screen_set_brightness). */
static volatile uint16_t light = BACKLIGHT_TOP;
/* It is lit. */
static volatile bool lit;

/* Sets the PWM's level, at once: a level is taken at the counter's wrap, up to
   9 ms away at BACKLIGHT_HZ, so the counter is put at its top (delivery 88) -
   dark is dark before the feed is stopped or the flash written. */
static void backlight_level(uint16_t level) {
    pwm_set_gpio_level(PIN_BACKLIGHT, level);
    pwm_set_counter(pwm_gpio_to_slice_num(PIN_BACKLIGHT), (uint16_t)(BACKLIGHT_TOP - 1u));
}

/* Turns the backlight on, as bright as set, or off. */
static void backlight(bool on) {
    lit = on;
    backlight_level(on ? light : 0u);
}

/* Gives the backlight's pin to the PWM, dark (delivery 88: slow, BACKLIGHT_HZ). */
static void backlight_start(void) {
    pwm_config cfg = pwm_get_default_config();
    float div = (float)clock_get_hz(clk_sys) / (float)(BACKLIGHT_HZ * BACKLIGHT_TOP);
    pwm_config_set_wrap(&cfg, BACKLIGHT_TOP - 1u);   /* so that the top is on all the time */
    pwm_config_set_clkdiv(&cfg, div < 1.0f ? 1.0f : div > 255.9f ? 255.9f : div);
    pwm_init(pwm_gpio_to_slice_num(PIN_BACKLIGHT), &cfg, true);
    backlight(false);
    gpio_set_function(PIN_BACKLIGHT, GPIO_FUNC_PWM);
}

/* How bright (screen.h): the percent squared, as the eye takes light, from
   where the backlight begins to light (BACKLIGHT_LOW) up - as the ResTouch's.
   Pimoroni's curve (181 to 946 of 6200 at 24 kHz, delivery 87) did nothing on
   the owner's panel. */
void screen_set_brightness(int percent) {
    uint32_t p = (uint32_t)percent;
    light = percent >= 100 ? BACKLIGHT_TOP
                           : (uint16_t)(BACKLIGHT_LOW + p * p * (BACKLIGHT_TOP - BACKLIGHT_LOW) / 10000u);
    if (lit)
        backlight_level(light);
    if (!lit)                            /* core 1 made it dark meanwhile */
        backlight_level(0u);
}

/* Sets the panel up by its SPI, as Pimoroni's common_init and
   set_rotation(ROTATE_0) do: reset, porches, gamma, voltages, the
   undocumented sequence for this panel, 18 bits a pixel, on. The
   backlight is left off. */
static void lcd_setup(void) {
    backlight_start();

    lcd_command0(0x01);                  /* SWRESET */
    sleep_ms(150);

    lcd_bank(0x10);                      /* command 2 BK0 */
    lcd_command(0xC0, 2, (const uint8_t[]){0x3b, 0x00});   /* LNESET: 480 lines */
    lcd_command(0xC1, 2, (const uint8_t[]){0x0d, 0x02});   /* PORCTRL */
    lcd_command(0xC2, 2, (const uint8_t[]){0x31, 0x01});   /* INVSET */
    lcd_command(0xCD, 1, (const uint8_t[]){0x08});         /* COLCTRL */
    lcd_command(0xB0, 16, (const uint8_t[]){0x00, 0x11, 0x18, 0x0e, 0x11, 0x06, 0x07, 0x08,
                                            0x07, 0x22, 0x04, 0x12, 0x0f, 0xaa, 0x31, 0x18});
    lcd_command(0xB1, 16, (const uint8_t[]){0x00, 0x11, 0x19, 0x0e, 0x12, 0x07, 0x08, 0x08,
                                            0x08, 0x22, 0x04, 0x11, 0x11, 0xa9, 0x32, 0x18});
    lcd_command(0xC3, 3, (const uint8_t[]){0x80, 0x2e, 0x0e});   /* RGBCTRL: HV mode */

    lcd_bank(0x11);                      /* command 2 BK1: voltages */
    lcd_command(0xB0, 1, (const uint8_t[]){0x60});         /* VHRS */
    lcd_command(0xB1, 1, (const uint8_t[]){0x32});         /* VCOMS */
    lcd_command(0xB2, 1, (const uint8_t[]){0x07});         /* VGHSS */
    lcd_command(0xB3, 1, (const uint8_t[]){0x80});         /* TESTCMD */
    lcd_command(0xB5, 1, (const uint8_t[]){0x49});         /* VGLS */
    lcd_command(0xB7, 1, (const uint8_t[]){0x85});         /* PWCTRL1 */
    lcd_command(0xB8, 1, (const uint8_t[]){0x21});         /* PWCTRL2 */
    lcd_command(0xC1, 1, (const uint8_t[]){0x78});         /* PDR1 */
    lcd_command(0xC2, 1, (const uint8_t[]){0x78});         /* PDR2 */

    /* Pimoroni: "probably specific to TL040WVS03CT15-H1263A ... not
       documented in the ST7701s datasheet. Display does not work when
       removing those". */
    lcd_command(0xE0, 3, (const uint8_t[]){0x00, 0x1b, 0x02});
    lcd_command(0xE1, 11, (const uint8_t[]){0x08, 0xa0, 0x00, 0x00, 0x07, 0xa0, 0x00, 0x00,
                                            0x00, 0x44, 0x44});
    lcd_command(0xE2, 12, (const uint8_t[]){0x11, 0x11, 0x44, 0x44, 0xed, 0xa0, 0x00, 0x00,
                                            0xec, 0xa0, 0x00, 0x00});
    lcd_command(0xE3, 4, (const uint8_t[]){0x00, 0x00, 0x11, 0x11});
    lcd_command(0xE4, 2, (const uint8_t[]){0x44, 0x44});
    lcd_command(0xE5, 16, (const uint8_t[]){0x0a, 0xe9, 0xd8, 0xa0, 0x0c, 0xeb, 0xd8, 0xa0,
                                            0x0e, 0xed, 0xd8, 0xa0, 0x10, 0xef, 0xd8, 0xa0});
    lcd_command(0xE6, 4, (const uint8_t[]){0x00, 0x00, 0x11, 0x11});
    lcd_command(0xE7, 2, (const uint8_t[]){0x44, 0x44});
    lcd_command(0xE8, 16, (const uint8_t[]){0x09, 0xe8, 0xd8, 0xa0, 0x0b, 0xea, 0xd8, 0xa0,
                                            0x0d, 0xec, 0xd8, 0xa0, 0x0f, 0xee, 0xd8, 0xa0});
    lcd_command(0xEB, 7, (const uint8_t[]){0x02, 0x00, 0xe4, 0xe4, 0x88, 0x00, 0x40});
    lcd_command(0xEC, 2, (const uint8_t[]){0x3c, 0x00});
    lcd_command(0xED, 16, (const uint8_t[]){0xab, 0x89, 0x76, 0x54, 0x02, 0xff, 0xff, 0xff,
                                            0xff, 0xff, 0xff, 0x20, 0x45, 0x67, 0x98, 0xba});
    lcd_command(0x36, 1, (const uint8_t[]){0x00});         /* MADCTL */
    lcd_bank(0x13);                      /* command 2 BK3 */
    lcd_command(0xE5, 1, (const uint8_t[]){0xe4});

    lcd_bank(0x00);                      /* command 2 off */
    lcd_command(0x3A, 1, (const uint8_t[]){0x66});         /* COLMOD: 18 bits a pixel */

    lcd_command(0x36, 1, (const uint8_t[]){0x00});         /* ROTATE_0: MADCTL */
    lcd_bank(0x10);
    lcd_command(0xC7, 1, (const uint8_t[]){0x00});         /* ... and SDIR */
    lcd_bank(0x00);

    lcd_command0(0x21);                  /* INVON */
    sleep_ms(1);
    lcd_command0(0x11);                  /* SLPOUT */
    sleep_ms(120);
    lcd_command0(0x29);                  /* DISPON */
    sleep_ms(50);
}

/* Takes what the feed needs (PIO 1's machines and memory, two DMA
   channels, the pins, the SPI, the interrupts' handlers) and sets the
   panel up. Returns false, with fail_reason set, when something was not
   free. */
static bool screen_setup(void) {
    int sm_t = pio_claim_unused_sm(FEED_PIO, false);
    int sm_p = pio_claim_unused_sm(FEED_PIO, false);
    if (sm_t < 0 || sm_p < 0) {
        fail_reason = "PIO 1 has no free state machines";
        return false;
    }
    sm_timing = (uint)sm_t;
    sm_pixels = (uint)sm_p;
    if (!pio_can_add_program_at_offset(FEED_PIO, &st7701_timing_program, 0) ||
        !pio_can_add_program(FEED_PIO, &st7701_parallel_program)) {
        fail_reason = "PIO 1 has no room for the programs";
        return false;
    }
    off_timing = (uint)pio_add_program(FEED_PIO, &st7701_timing_program);
    off_pixels = (uint)pio_add_program(FEED_PIO, &st7701_parallel_program);
    int d1 = dma_claim_unused_channel(false);
    int d2 = dma_claim_unused_channel(false);
    if (d1 < 0 || d2 < 0) {
        fail_reason = "no free DMA channels";
        return false;
    }
    dma_pixels = (uint)d1;
    dma_next = (uint)d2;

    spi_init(LCD_SPI, LCD_SPI_HZ);
    spi_set_format(LCD_SPI, 9, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
    gpio_init(PIN_LCD_CS);
    gpio_set_dir(PIN_LCD_CS, GPIO_OUT);
    gpio_put(PIN_LCD_CS, 1);
    gpio_set_function(PIN_LCD_DAT, GPIO_FUNC_SPI);
    gpio_set_function(PIN_LCD_CLK, GPIO_FUNC_SPI);

    for (uint i = 0; i < 4; i++)         /* HSYNC, VSYNC, DE, the clock */
        pio_gpio_init(FEED_PIO, PIN_HSYNC + i);
    for (uint i = 0; i < 16; i++)
        pio_gpio_init(FEED_PIO, PIN_D0 + i);
    for (uint i = 16; i < 18; i++) {     /* D16, D17 low */
        gpio_init(PIN_D0 + i);
        gpio_set_dir(PIN_D0 + i, GPIO_OUT);
        gpio_put(PIN_D0 + i, false);
    }
    pio_sm_set_consecutive_pindirs(FEED_PIO, sm_pixels, PIN_D0, 16, true);
    pio_sm_set_consecutive_pindirs(FEED_PIO, sm_pixels, PIN_HSYNC, 4, true);

    irq_set_exclusive_handler(pio_get_irq_num(FEED_PIO, 1), timing_isr);
    irq_set_priority(pio_get_irq_num(FEED_PIO, 1), 0x40);
    irq_set_exclusive_handler(pio_get_irq_num(FEED_PIO, 0), line_isr);
    irq_set_priority(pio_get_irq_num(FEED_PIO, 0), 0x40);

    lcd_setup();
    return true;
}

/* ---- drawing (core 1) ----------------------------------------------------- */

/* Fills rows y0 - y1 - 1 of a picture w pixels wide with a colour. */
static void fill_rows(uint16_t *fb, int w, int y0, int y1, uint16_t colour) {
    uint32_t two = ((uint32_t)colour << 16) | colour;
    uint32_t *p = (uint32_t *)(fb + (size_t)y0 * (size_t)w);
    uint32_t *end = (uint32_t *)(fb + (size_t)y1 * (size_t)w);
    while (p < end)
        *p++ = two;
}

/* Fills rows y0 - y1 - 1, columns x0 - x1 - 1, of a picture w pixels
   wide with a colour. */
static void fill_rows_x(uint16_t *fb, int w, int y0, int y1, int x0, int x1, uint16_t colour) {
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++)
            fb[(size_t)y * (size_t)w + (size_t)x] = colour;
}

/* Writes a line of text at x, y, each font pixel s x s, cut at the
   picture's edges; characters outside the font are left out. */
static void draw_text(uint16_t *fb, int w, int h, int x, int y, int s,
                      const char *text, uint16_t colour) {
    for (; *text && x + 8 * s <= w; text++, x += 8 * s) {
        unsigned char c = (unsigned char)*text;
        if (c < FONT8X8_FIRST || c > FONT8X8_LAST)
            continue;
        const uint8_t *glyph = font8x8[c - FONT8X8_FIRST];
        for (int r = 0; r < 8; r++) {
            uint8_t bits = glyph[r];
            for (int col = 0; bits; col++, bits >>= 1) {
                if (!(bits & 1u))
                    continue;
                for (int dy = 0; dy < s; dy++) {
                    int py = y + r * s + dy;
                    if (py >= h)
                        break;
                    uint16_t *p = fb + (size_t)py * (size_t)w + x + col * s;
                    for (int dx = 0; dx < s; dx++)
                        p[dx] = colour;
                }
            }
        }
    }
}

/* The splash is made for this screen's picture (tools/make_splash.py). */
_Static_assert(SPLASH_W == HALF_W && SPLASH_H == HALF_H, "the splash is not the picture's size");

/* The splash's status line: its row in the 240 x 240 picture (under
   the shelf, which ends at row 227) and its colour (the strap-line's). */
#define SPLASH_STATUS_Y 230
/* The status line's colour. */
#define SPLASH_STATUS COLOUR(214u, 222u, 234u)

/* The splash's palette in the panel's pixel format (made at its first
   drawing). */
static uint16_t splash_colours[SPLASH_COLOURS];

/* Draws the splash (splash_presto.h, run-length codes from flash) into
   the picture being fed: as it is at 240 wide, each pixel 2 x 2 at 480. */
static void draw_splash(void) {
    for (int i = 0; i < SPLASH_COLOURS; i++)
        splash_colours[i] = COLOUR(splash_palette[i][0], splash_palette[i][1], splash_palette[i][2]);
    int s = feed_w / SPLASH_W;           /* 1 or 2 */
    const uint8_t *code = splash_codes;
    for (int y = 0; y < SPLASH_H; y++) {
        uint16_t *row = feed_fb + (size_t)y * (size_t)s * (size_t)feed_w;
        for (int x = 0; x < SPLASH_W;) {
            int run = code[0];
            uint16_t colour = splash_colours[code[1]];
            code += 2;
            for (int k = 0; k < run * s; k++)
                row[x * s + k] = colour;
            x += run;
        }
        if (s == 2)                      /* the row again under itself */
            memcpy(row + feed_w, row, (size_t)feed_w * sizeof *row);
    }
}

/* The graph's bars' colours by kind (screen.h): amber (the splash's),
   red, blue, magenta. */
static const uint16_t graph_colours[4] = {
    COLOUR(255u, 190u, 40u), COLOUR(230u, 40u, 40u), COLOUR(60u, 120u, 255u), COLOUR(220u, 60u, 220u),
};

/* A graph colour's weight when columns share a pixel: a shortage of
   memory over a resend over a shut window over nothing (delivery 26). */
static int kind_weight(uint8_t kind) {
    static const int weight[4] = {0, 2, 1, 3};   /* PLAIN, RESENT, SHUT, NO_MEMORY */
    return weight[kind & 3u];
}

/* The bars that fall in pixel column c of w: the lowest of them (a hole
   is not hidden) in the weightiest colour (delivery 26). */
static void column_bar(int c, int w, int *height, uint8_t *kind) {
    int i0 = (c * bars_n_now) / w, i1 = ((c + 1) * bars_n_now) / w;
    if (i1 <= i0)
        i1 = i0 + 1;
    int h = 255;
    uint8_t k = GRAPH_PLAIN;
    for (int i = i0; i < i1 && i < bars_n_now; i++) {
        if (bars_now[i] < h)
            h = bars_now[i];
        if (kind_weight(kinds_now[i]) > kind_weight(k))
            k = kinds_now[i];
    }
    *height = h;
    *kind = k;
}

/* Draws the speed graph (screen_set_graph) under the lines: the labels
   over its ends, a bar for each column - its height the bar's 0 - 255 of
   the graph's - and a base line. s is the picture's scale (1 at 240). */
static void draw_graph(int s) {
    int x0 = 8 * s, x1 = feed_w - 8 * s;
    int ytop = 8 * s + SCREEN_LINES * 12 * s + 4 * s;   /* under the lines */
    int ybase = feed_h - 6 * s;
    int ybars = ytop + 10 * s;           /* under the labels */
    if (ybase - ybars < 8 * s || bars_n_now <= 0)
        return;
    draw_text(feed_fb, feed_w, feed_h, x0, ytop, s, labels_now[0], WHITE);
    int rlen = (int)strlen(labels_now[1]);
    draw_text(feed_fb, feed_w, feed_h, x1 - rlen * 8 * s, ytop, s, labels_now[1], WHITE);
    int w = x1 - x0, h = ybase - ybars;
    for (int c = 0; c < w; c++) {
        int v;
        uint8_t kind;
        column_bar(c, w, &v, &kind);
        int bh = (v * h + 127) / 255;
        uint16_t colour = graph_colours[kind & 3u];
        if (bh < 2 * s && kind != GRAPH_PLAIN)
            bh = 2 * s;                  /* a hole's colour still seen */
        for (int y = ybase - bh; y < ybase; y++)
            feed_fb[(size_t)y * (size_t)feed_w + (size_t)(x0 + c)] = colour;
    }
    fill_rows_x(feed_fb, feed_w, ybase, ybase + s, x0, x1, WHITE);
}

/* Draws a QR code's picture (screen_qr): its lines centred, the code on
   white between them, its modules as large as fit. s is the picture's scale
   (1 at 240). */
static void draw_qr(int s) {
    static const uint8_t line_y[4] = {4, 16, 217, 229};   /* at 240 high */
    fill_rows(feed_fb, feed_w, 0, feed_h, BLACK);
    for (int i = 0; i < 4; i++) {
        int x = (feed_w - (int)strlen(lines_now[i]) * 8 * s) / 2;
        draw_text(feed_fb, feed_w, feed_h, x > 0 ? x : 0, line_y[i] * s, s, lines_now[i], WHITE);
    }
    int m = 185 * s / (qr_size_now + 8);   /* a module, with four of white at each side */
    int side = m * (qr_size_now + 8);
    int x0 = (feed_w - side) / 2, y0 = 28 * s + (185 * s - side) / 2;
    fill_rows_x(feed_fb, feed_w, y0, y0 + side, x0, x0 + side, WHITE);
    for (int y = 0; y < qr_size_now; y++)
        for (int x = 0; x < qr_size_now; x++)
            if (qr_now[y] >> x & 1u)
                fill_rows_x(feed_fb, feed_w, y0 + (y + 4) * m, y0 + (y + 5) * m, x0 + (x + 4) * m,
                            x0 + (x + 5) * m, BLACK);
}

/* Draws a whole picture into the one being fed: black, a coloured band
   that moves with n when band is set (so each picture differs), then the
   lines - as spike/speedtest.py's show(). The text is 16 panel pixels
   high in both sizes. */
static void draw_picture(bool band, uint32_t n) {
    int s = feed_w == PANEL_W ? 2 : 1;
    if (splash_now && !band) {
        draw_splash();
        if (n_now > 0) {                 /* the status, centred under the shelf */
            int len = (int)strlen(lines_now[0]);
            int x = (feed_w - len * 8 * s) / 2;
            draw_text(feed_fb, feed_w, feed_h, x > 0 ? x : 0, SPLASH_STATUS_Y * s, s, lines_now[0],
                      SPLASH_STATUS);
        }
        return;
    }
    if (qr_size_now > 0 && !band) {
        draw_qr(s);
        return;
    }
    if (paint_now && !band) {
        const screen_canvas_t on = {feed_fb + (size_t)paint_y0 * (size_t)feed_w, feed_w, paint_y0, paint_y1};
        fill_rows(feed_fb, feed_w, paint_y0, paint_y1, BLACK);
        paint_now(&on);
        return;
    }
    fill_rows(feed_fb, feed_w, 0, feed_h, BLACK);
    if (band) {
        int bh = feed_h / 8;
        int y = (int)((n * 7u) % (uint32_t)(feed_h - bh));
        fill_rows(feed_fb, feed_w, y, y + bh, band_colours[n % 4u]);
    }
    for (int i = 0; i < n_now; i++)
        draw_text(feed_fb, feed_w, feed_h, 8 * s, 8 * s + i * 12 * s, s, lines_now[i], WHITE);
    if (bars_n_now > 0)
        draw_graph(s);
}

/* ---- core 1 --------------------------------------------------------------- */

/* Does core 0's last ask: the lines taken, the mode set (the feed
   stopped, or started at the size wanted, with the backlight off while
   it starts), the picture drawn. */
static void do_ask(uint32_t *n) {
    uint32_t gen = asked_gen;
    __dmb();
    screen_mode_t mode = asked_mode;
    n_now = asked_n;
    memcpy(lines_now, asked_lines, sizeof lines_now);
    splash_now = asked_splash;
    bars_n_now = asked_bars_n;
    memcpy(bars_now, asked_bars, sizeof bars_now);
    memcpy(kinds_now, asked_kinds, sizeof kinds_now);
    memcpy(labels_now, asked_labels, sizeof labels_now);
    qr_size_now = asked_qr_size;
    memcpy(qr_now, asked_qr, sizeof qr_now);
    paint_now = asked_paint;
    paint_y0 = asked_y0;
    paint_y1 = asked_y1;

    if (mode != mode_now) {
        int width = (mode == SCREEN_HALF || PRESTO_LWIP_SRAM) ? HALF_W : PANEL_W;
        if (mode == SCREEN_OFF) {
            backlight(false);
            if (fed)
                feed_stop();
        } else if (!fed || feed_w != width) {
            backlight(false);
            if (fed)
                feed_stop();
            feed_w = width;              /* draw_picture's size, before the feed */
            feed_h = width == PANEL_W ? PANEL_H : HALF_H;
            feed_fb = fb;
            draw_picture(mode != SCREEN_STILL, *n);
            feed_start(width);
            feed_wait_frames();
            backlight(true);
        }
        mode_now = mode;
    }
    if (mode_now != SCREEN_OFF)
        draw_picture(mode_now != SCREEN_STILL, (*n)++);
    __dmb();
    done_gen = gen;
    __sev();
}

/* Core 1: sets the screen up, says so to core 0, then does its asks,
   reads the card ahead for core 0 when a stream is going (delivery 13)
   and, in DRAW and HALF, draws picture after picture. */
static void core1_main(void) {
    uint32_t n = 0;
    core1_at = CORE1_AT_START;
    bool ok = screen_setup();
    multicore_fifo_push_blocking(ok ? 1u : 0u);
    if (!ok)
        return;
    flash_safe_execute_core_init();      /* stands still when core 0 writes flash (store.c, delivery 68) */
    for (;;) {
        core1_beats = core1_beats + 1u;  /* watched by core 0 (delivery 35) */
        if (asked_gen != done_gen) {
            core1_at = CORE1_AT_ASK;
            do_ask(&n);
        }
        bool worked = false;
#if CARD
        core1_at = CORE1_AT_CARD;
        worked = card_core1_step();      /* the card read ahead (card.h) */
#endif
        if (mode_now == SCREEN_DRAW || mode_now == SCREEN_HALF) {
            core1_at = CORE1_AT_DRAW;
            draw_picture(true, n++);
            frames_drawn = frames_drawn + 1u;
        } else if (!worked) {
            core1_at = CORE1_AT_WAIT;
            __wfe();                     /* woken by core 0, or each frame */
        }
    }
}

/* ---- core 0's side -------------------------------------------------------- */

/* Puts an ask (mode and lines) where core 1 takes it. */
static void ask(screen_mode_t mode, const char lines[][SCREEN_LINE_LEN], int n) {
    if (n < 0)
        n = 0;
    if (n > SCREEN_LINES)
        n = SCREEN_LINES;
    memset(asked_lines, 0, sizeof asked_lines);
    for (int i = 0; i < n; i++) {
        strncpy(asked_lines[i], lines[i], SCREEN_LINE_LEN - 1);
        asked_lines[i][SCREEN_LINE_LEN - 1] = '\0';
    }
    asked_n = n;
    asked_mode = mode;
    asked_splash = false;
    asked_paint = NULL;
    memcpy(asked_bars, staged_bars, sizeof asked_bars);
    memcpy(asked_kinds, staged_kinds, sizeof asked_kinds);
    memcpy(asked_labels, staged_labels, sizeof asked_labels);
    asked_bars_n = staged_n;
    asked_qr_size = 0;
    __dmb();
    asked_gen = asked_gen + 1u;
    __sev();
}

/* Puts an ask for the splash (STILL) where core 1 takes it, with a
   status line under the shelf (none when status is empty). */
static void ask_splash(const char *status) {
    memset(asked_lines, 0, sizeof asked_lines);
    strncpy(asked_lines[0], status, SCREEN_LINE_LEN - 1);
    asked_n = status[0] ? 1 : 0;
    asked_mode = SCREEN_STILL;
    asked_splash = true;
    asked_paint = NULL;
    asked_bars_n = 0;
    asked_qr_size = 0;
    __dmb();
    asked_gen = asked_gen + 1u;
    __sev();
}

/* Waits until core 1 has done the last ask, up to ms milliseconds. */
static bool wait_done(uint32_t ms) {
    absolute_time_t until = make_timeout_time_ms(ms);
    while (done_gen != asked_gen) {
        if (time_reached(until))
            return false;
        sleep_us(200);
    }
    return true;
}

/* Starts the screen (screen.h): core 1 launched, its answer and
   first picture waited for. */
bool screen_start(void) {
    ask_splash("Starting");              /* core 1 does it once it is up */
    multicore_launch_core1(core1_main);
    uint32_t ok = 0;
    if (!multicore_fifo_pop_timeout_us(3000000, &ok) || !ok) {
        printf("screen: not started - %s\n",
               fail_reason ? fail_reason : "core 1 did not answer");
        return false;
    }
    started = true;
    if (!wait_done(2000)) {
        printf("screen: core 1 did not draw the first picture\n");
        return false;
    }
    return true;
}

/* Shows the splash with a status line under it (screen.h), once the ask
   before is done, and waits until it is drawn. */
bool screen_splash(const char *status) {
    if (!started)
        return false;
    if (!wait_done(2000))
        return false;
    ask_splash(status);
    return wait_done(2000);
}

/* Shows a QR code between its lines (screen.h), once the ask before is
   done, and waits until it is drawn. */
bool screen_qr(const char lines[4][SCREEN_LINE_LEN], const uint64_t *rows, int size) {
    if (!started || !wait_done(2000))
        return false;
    if (size < 0 || size > SCREEN_QR_MAX)
        size = 0;
    memset(asked_lines, 0, sizeof asked_lines);
    asked_paint = NULL;
    memcpy(asked_lines, lines, 4 * sizeof asked_lines[0]);
    memcpy(asked_qr, rows, (size_t)size * sizeof asked_qr[0]);
    asked_n = 4;
    asked_mode = SCREEN_STILL;
    asked_splash = false;
    asked_bars_n = 0;
    asked_qr_size = size;
    __dmb();
    asked_gen = asked_gen + 1u;
    __sev();
    return wait_done(2000);
}

/* Nothing is being drawn (screen.h). */
bool screen_ready(void) {
    return started && done_gen == asked_gen;
}

/* A picture drawn by who asks (screen.h). */
bool screen_paint(screen_paint_fn paint, int y0, int y1) {
    if (!screen_ready())
        return false;
    int w, h;
    screen_grab_size(&w, &h);
    bool all = asked_paint != paint || asked_mode != SCREEN_STILL;
    asked_y0 = all || y0 < 0 ? 0 : y0;
    asked_y1 = all || y1 > h ? h : y1;
    asked_paint = paint;
    asked_n = 0;
    asked_mode = SCREEN_STILL;
    asked_splash = false;
    asked_bars_n = 0;
    asked_qr_size = 0;
    __dmb();
    asked_gen = asked_gen + 1u;
    __sev();
    return true;
}

/* Stages the graph for the next ask (screen.h). */
void screen_set_graph(const uint8_t *bars, const uint8_t *kinds, int n, const char *top_label,
                      const char *right_label) {
    if (n < 0 || bars == NULL)
        n = 0;
    if (n > SCREEN_GRAPH_MAX)
        n = SCREEN_GRAPH_MAX;
    if (n > 0) {
        memcpy(staged_bars, bars, (size_t)n);
        if (kinds)
            memcpy(staged_kinds, kinds, (size_t)n);
        else
            memset(staged_kinds, GRAPH_PLAIN, (size_t)n);
    }
    staged_n = n;
    snprintf(staged_labels[0], SCREEN_LABEL_LEN, "%s", top_label ? top_label : "");
    snprintf(staged_labels[1], SCREEN_LABEL_LEN, "%s", right_label ? right_label : "");
}

/* A pixel of the panel's format (RGB565, its bytes swapped - COLOUR) as
   red, green, blue into rgb. */
static void pixel_rgb(uint16_t p, uint8_t *rgb) {
    uint16_t v = (uint16_t)((p >> 8) | (p << 8));
    uint8_t r = (uint8_t)((v >> 11) & 31u), g = (uint8_t)((v >> 5) & 63u), b = (uint8_t)(v & 31u);
    rgb[0] = (uint8_t)(r << 3 | r >> 2);
    rgb[1] = (uint8_t)(g << 2 | g >> 4);
    rgb[2] = (uint8_t)(b << 3 | b >> 2);
}

/* The picture's size (screen.h): the size being fed, or the build's
   when the feed has not started. */
void screen_grab_size(int *w, int *h) {
    int fw = feed_w ? feed_w : (PRESTO_LWIP_SRAM ? HALF_W : PANEL_W);
    *w = fw;
    *h = fw == PANEL_W ? PANEL_H : HALF_H;
}

/* A row of the picture, read from it as it is (screen.h). */
void screen_grab_row(int y, uint8_t *rgb) {
    int w, h;
    screen_grab_size(&w, &h);
    if (y < 0 || y >= h)
        return;
    const uint16_t *row = fb + (size_t)y * (size_t)w;
    for (int x = 0; x < w; x++)
        pixel_rgb(row[x], rgb + 3 * x);
}

/* Leaves the mode and lines for core 1, without waiting (screen.h). */
bool screen_post(screen_mode_t mode, const char lines[][SCREEN_LINE_LEN], int n) {
    if (!started || done_gen != asked_gen)
        return false;
    ask(mode, lines, n);
    return true;
}

/* Sets the mode and lines (screen.h) once the ask before is done. */
bool screen_show(screen_mode_t mode, const char lines[][SCREEN_LINE_LEN], int n) {
    if (!started)
        return false;
    if (!wait_done(2000))                /* the ask before, if still going */
        return false;
    ask(mode, lines, n);
    return wait_done(2000);
}

/* True for every mode: the Presto has them all (screen.h). */
bool screen_has_mode(screen_mode_t mode) {
    return (unsigned)mode < (unsigned)SCREEN_MODES;
}

/* The Presto's screen, as the board's first lines name it (screen.h). */
const char *screen_name(void) {
#if PRESTO_LWIP_SRAM
    return "Presto 240 x 240 doubled, every mode (lwIP in SRAM)";
#else
    return "Presto 480 x 480 (ST7701, PIO and DMA from SRAM; lwIP in PSRAM)";
#endif
}

/* The pictures drawn so far (screen.h). */
uint32_t screen_frames_drawn(void) {
    return frames_drawn;
}

/* Core 1's times round its loop (screen.h). */
uint32_t screen_core1_beats(void) {
    return core1_beats;
}

/* Where core 1 is, or was before a watchdog restart (screen.h). */
uint32_t screen_core1_at(void) {
    return core1_at;
}

/* The frames fed so far (screen.h). */
uint32_t screen_frames_fed(void) {
    return frames_fed;
}
