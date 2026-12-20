/* restouch_screen.c - the ResTouch 3.5's screen for the timing test
   (screen.h; notes/spike.md 3.2, 8). NOT product code.

   Waveshare's Pico-ResTouch-LCD-3.5: an ILI9488 (480 x 320) on a 16-bit
   parallel bus, fed from SPI by two shift registers (74HC4094) and a
   counter - so the SPI may run fast (Waveshare: 60 MHz tested) and a
   pixel is RGB565, two bytes. As Waveshare's demo driver does
   (LCD_Driver.c in their Pico-ResTouch-LCD-X_X_Code): a command goes as
   one byte with DC low, each of its data as two (0, then the byte) with
   DC high; the setup's values are theirs (not their code). Its pins,
   Waveshare's: SPI1 - GPIO 10 clock, 11 data out; 8 DC, 9 the panel's
   CS, 13 backlight, 15 reset; 16 the touch's CS and 22 the card's CS
   held high so neither answers.

   THE PANEL KEEPS ITS PICTURE: in STILL one picture is sent and then
   nothing; in DRAW core 1 draws the whole picture again and again, in
   strips of STRIP_ROWS lines into two buffers in turn, and DMA sends
   each strip over SPI while the next is drawn. No framebuffer: the
   strips are 60 KB, so the Pico 2 W (520 KB, no PSRAM) has room.

   THE CARD SHARES THE SPI (delivery 47): the card slot is on SPI1 too
   (card.c), so each strip is sent on its own - the bus taken
   (card_bus_take), the LCD's clock set, the panel's window set to the
   strip's rows, the strip sent, the panel deselected, the bus given back
   with the card's clock - and the card may move a block between two
   strips. Core 1 also reads the card ahead for a stream, as the
   Presto's does (card_core1_step). */

#include <stdio.h>
#include <string.h>

#include "pico/stdlib.h"
#include "pico/multicore.h"
#include "pico/flash.h"
#include "hardware/dma.h"
#include "hardware/clocks.h"
#include "hardware/pwm.h"
#include "hardware/spi.h"
#include "hardware/sync.h"

#include "screen.h"
#include "font8x8.h"
#if CARD
#include "card.h"
#endif
#include "splash_restouch.h"

/* The panel's width in pixels (landscape). */
#define PANEL_W 480
/* The panel's height in pixels. */
#define PANEL_H 320
/* Lines in a strip: the picture is drawn and sent PANEL_H / STRIP_ROWS
   strips at a time. */
#define STRIP_ROWS 32
/* How many strips make the picture. */
#define STRIPS (PANEL_H / STRIP_ROWS)

#ifndef RESTOUCH_ROTATE_180
/* 1: the picture turned 180 degrees (CMakeLists.txt's option
   PICOPANEL_ROTATE_180 - delivery 48, the owner 18:02 "can I rotate the
   screen 180?"). */
#define RESTOUCH_ROTATE_180 0
#endif
/* The panel's MADCTL: landscape (MV) with BGR (0x28); turned 180
   degrees, the rows' and columns' order flipped too (MY, MX: 0xE8). */
#define LCD_MADCTL (RESTOUCH_ROTATE_180 ? 0xE8 : 0x28)

/* The SPI the panel is on. */
#define LCD_SPI spi1
/* The SPI speed asked for; the SDK gives the nearest it can at or
   below it (37.5 MHz at 150 MHz) - printed at the start. Below
   Waveshare's 60, as the shift registers are 74HC parts at 3.3 V. */
#define LCD_SPI_HZ (40u * 1000u * 1000u)

/* Data/command: low for a command, high for its data and pixels. */
#define PIN_DC 8
/* The panel's chip select (low: selected). */
#define PIN_CS 9
/* The SPI clock. */
#define PIN_CLK 10
/* The SPI data out. */
#define PIN_MOSI 11
/* The backlight (high: on), by PWM since delivery 87. */
#define PIN_BL 13
/* The backlight PWM's top value: full brightness. */
#define BACKLIGHT_TOP 10000u
/* Its frequency, in Hz: as Waveshare's MicroPython demo for this screen. */
#define BACKLIGHT_HZ 1000u
/* The level the percents count up from (delivery 89): a little over the
   shortest pulse that lights this backlight - on the owner's panel N 24 of
   delivery 87's curve (670, 67 us) was the first to show a picture, 23 being 623
   (2026-12-20 00:32). The rest over it is for a colder board or a lower supply. */
#define BACKLIGHT_LOW 720u
/* The panel's reset (low: in reset). */
#define PIN_RST 15
/* The touch controller's chip select, held high. */
#define PIN_TP_CS 16
/* The card's chip select (SDIO D3), held high. */
#define PIN_SD_CS 22

/* A colour as the strips hold it: RGB565 with its two bytes swapped, so
   that the bytes in memory go out high byte first (8-bit DMA). */
#define COLOUR(r, g, b) ((uint16_t)(((((r) & 0xF8u) << 8 | ((g) & 0xFCu) << 3 | (b) >> 3) >> 8) | \
                                    ((((r) & 0xF8u) << 8 | ((g) & 0xFCu) << 3 | (b) >> 3) & 0xFFu) << 8))
/* Black. */
#define BLACK COLOUR(0u, 0u, 0u)
/* White: the text. */
#define WHITE COLOUR(255u, 255u, 255u)

/* The band's colours in DRAW, one a picture in turn (as the Presto's). */
static const uint16_t band_colours[4] = {
    COLOUR(200u, 40u, 40u), COLOUR(40u, 200u, 40u),
    COLOUR(40u, 80u, 220u), COLOUR(220u, 180u, 30u),
};

/* The two strips: one drawn while the other is sent. */
static uint16_t strips[2][PANEL_W * STRIP_ROWS] __attribute__((aligned(4)));
/* The DMA channel that sends a strip to the SPI. */
static uint dma_ch;
/* The SPI speed the SDK gave, in Hz. */
static uint spi_hz;
/* The LCD's clock as set up (SSPCPSR), set again at each take of the
   bus. */
static uint32_t lcd_cpsr;
/* The LCD's clock and format as set up (SSPCR0). */
static uint32_t lcd_cr0;
/* The screen's name with its SPI speed, for screen_name(). */
static char name_text[64];

/* Whole pictures drawn by core 1 since the start (DRAW). */
static volatile uint32_t frames_drawn;
/* Times core 1 has gone round its loop (screen.h, delivery 35). */
static volatile uint32_t core1_beats;
/* Where core 1 is (CORE1_AT_*), kept over a watchdog restart. */
static volatile uint32_t __uninitialized_ram(core1_at);
/* Whole pictures sent to the panel since the start. */
static volatile uint32_t frames_fed;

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
/* The last ask core 1 has done (mode set, picture sent). */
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

/* ---- the panel (core 1) -------------------------------------------------- */

/* Takes the SPI for the LCD (the card's too, delivery 47) and sets the
   LCD's clock on it. */
static void bus_take(void) {
#if CARD
    card_bus_take();
#endif
    spi_hw_t *hw = spi_get_hw(LCD_SPI);
    uint32_t enabled = hw->cr1 & SPI_SSPCR1_SSE_BITS;
    hw_clear_bits(&hw->cr1, SPI_SSPCR1_SSE_BITS);
    hw->cpsr = lcd_cpsr;
    hw->cr0 = lcd_cr0;
    hw_set_bits(&hw->cr1, enabled);
}

/* Gives the SPI back: the bus idle, what came back thrown away (the
   card must find the receive FIFO empty), the card's clock put back. */
static void bus_give(void) {
    while (spi_is_busy(LCD_SPI))
        tight_loop_contents();
    while (spi_is_readable(LCD_SPI))
        (void)spi_get_hw(LCD_SPI)->dr;
    spi_get_hw(LCD_SPI)->icr = SPI_SSPICR_RORIC_BITS;
#if CARD
    card_bus_give();
#endif
}

/* Sends the panel a command: one byte, DC low. */
static void lcd_command(uint8_t cmd) {
    gpio_put(PIN_DC, 0);
    gpio_put(PIN_CS, 0);
    spi_write_blocking(LCD_SPI, &cmd, 1);
    gpio_put(PIN_CS, 1);
}

/* Sends the panel a command's data bytes: each as two bytes (0, then
   the byte), DC high - the shift registers take 16 bits at a time. */
static void lcd_data(size_t len, const uint8_t *data) {
    for (size_t i = 0; i < len; i++) {
        uint8_t word[2] = {0x00, data[i]};
        gpio_put(PIN_DC, 1);
        gpio_put(PIN_CS, 0);
        spi_write_blocking(LCD_SPI, word, 2);
        gpio_put(PIN_CS, 1);
    }
}

/* Sends a command and its data. */
static void lcd_command_data(uint8_t cmd, size_t len, const uint8_t *data) {
    lcd_command(cmd);
    lcd_data(len, data);
}

/* The backlight's PWM level when lit (screen_set_brightness). */
static volatile uint16_t light = BACKLIGHT_TOP;
/* It is lit. */
static volatile bool lit;

/* Turns the backlight on, as bright as set, or off. */
static void backlight(bool on) {
    lit = on;
    pwm_set_gpio_level(PIN_BL, on ? light : 0u);
}

/* Gives the backlight's pin to the PWM, dark. */
static void backlight_start(void) {
    pwm_config cfg = pwm_get_default_config();
    pwm_config_set_wrap(&cfg, BACKLIGHT_TOP - 1u);   /* so that the top is on all the time */
    pwm_config_set_clkdiv(&cfg, (float)clock_get_hz(clk_sys) / (float)(BACKLIGHT_HZ * BACKLIGHT_TOP));
    pwm_init(pwm_gpio_to_slice_num(PIN_BL), &cfg, true);
    backlight(false);
    gpio_set_function(PIN_BL, GPIO_FUNC_PWM);
}

/* How bright (screen.h): the percent squared, as the eye takes light, from
   where the backlight begins to light (BACKLIGHT_LOW) up. */
void screen_set_brightness(int percent) {
    uint32_t p = (uint32_t)percent;
    light = percent >= 100 ? BACKLIGHT_TOP
                           : (uint16_t)(BACKLIGHT_LOW + p * p * (BACKLIGHT_TOP - BACKLIGHT_LOW) / 10000u);
    if (lit)
        pwm_set_gpio_level(PIN_BL, light);
    if (!lit)                            /* core 1 made it dark meanwhile */
        pwm_set_gpio_level(PIN_BL, 0u);
}

/* Takes the pins, the SPI and a DMA channel, resets the panel and sets
   it up as Waveshare's demo does for the 3.5 (their LCD_InitReg), then
   landscape, 480 x 320 (their U2D_R2L). The backlight is left off.
   Returns false, with fail_reason set, when no DMA channel was free. */
static bool screen_setup(void) {
    int ch = dma_claim_unused_channel(false);
    if (ch < 0) {
        fail_reason = "no free DMA channel";
        return false;
    }
    dma_ch = (uint)ch;

    const uint outs[] = {PIN_DC, PIN_CS, PIN_BL, PIN_RST, PIN_TP_CS, PIN_SD_CS};
    for (size_t i = 0; i < sizeof outs / sizeof outs[0]; i++) {
        gpio_init(outs[i]);
        gpio_set_dir(outs[i], GPIO_OUT);
    }
    gpio_put(PIN_CS, 1);
    gpio_put(PIN_TP_CS, 1);
    gpio_put(PIN_SD_CS, 1);
    gpio_put(PIN_BL, 0);
    backlight_start();
    gpio_put(PIN_DC, 1);

#if CARD
    card_bus_take();                     /* the card's driver may not have set the SPI up yet */
#endif
    spi_hz = spi_init(LCD_SPI, LCD_SPI_HZ);
    spi_set_format(LCD_SPI, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
    lcd_cpsr = spi_get_hw(LCD_SPI)->cpsr;
    lcd_cr0 = spi_get_hw(LCD_SPI)->cr0;
    gpio_set_function(PIN_CLK, GPIO_FUNC_SPI);
    gpio_set_function(PIN_MOSI, GPIO_FUNC_SPI);
    snprintf(name_text, sizeof name_text, "ResTouch 3.5 480 x 320 (ILI9488, SPI at %u.%u MHz)",
             spi_hz / 1000000u, (spi_hz / 100000u) % 10u);

    gpio_put(PIN_RST, 1);                /* reset (Waveshare: 500 ms each) */
    sleep_ms(50);
    gpio_put(PIN_RST, 0);
    sleep_ms(50);
    gpio_put(PIN_RST, 1);
    sleep_ms(150);

    lcd_command(0x21);                   /* INVON */
    lcd_command_data(0xC2, 1, (const uint8_t[]){0x33});           /* power, normal mode */
    lcd_command_data(0xC5, 3, (const uint8_t[]){0x00, 0x1e, 0x80});   /* VCOM */
    lcd_command_data(0xB1, 1, (const uint8_t[]){0xB0});           /* frame rate: 70 Hz */
    lcd_command_data(0x36, 1, (const uint8_t[]){LCD_MADCTL});     /* MADCTL */
    lcd_command_data(0xE0, 15, (const uint8_t[]){0x00, 0x13, 0x18, 0x04, 0x0F, 0x06, 0x3a, 0x56,
                                                 0x4d, 0x03, 0x0a, 0x06, 0x30, 0x3e, 0x0f});
    lcd_command_data(0xE1, 15, (const uint8_t[]){0x00, 0x13, 0x18, 0x01, 0x11, 0x06, 0x38, 0x34,
                                                 0x4d, 0x06, 0x0d, 0x0b, 0x31, 0x37, 0x0f});
    lcd_command_data(0x3A, 1, (const uint8_t[]){0x55});           /* 16 bits a pixel */
    lcd_command(0x11);                   /* sleep out */
    sleep_ms(120);
    lcd_command(0x29);                   /* display on */
    lcd_command_data(0xB6, 2, (const uint8_t[]){0x00, 0x02});     /* scan: landscape */
    lcd_command_data(0x36, 1, (const uint8_t[]){LCD_MADCTL});     /* MADCTL: MV, BGR (turned: MY, MX) */
    sleep_ms(20);
    bus_give();
    return true;
}

/* ---- drawing and sending (core 1) ---------------------------------------- */

/* Fills rows y0 - y1 - 1 of a strip (STRIP_ROWS x PANEL_W) with a colour. */
static void fill_rows(uint16_t *strip, int y0, int y1, uint16_t colour) {
    uint32_t two = ((uint32_t)colour << 16) | colour;
    uint32_t *p = (uint32_t *)(strip + (size_t)y0 * PANEL_W);
    uint32_t *end = (uint32_t *)(strip + (size_t)y1 * PANEL_W);
    while (p < end)
        *p++ = two;
}

/* Writes the part of a line of text (at x, y of the picture, each font
   pixel s x s) that falls in the strip whose first picture row is top. */
static void draw_text(uint16_t *strip, int top, int x, int y, int s,
                      const char *text, uint16_t colour) {
    if (y + 8 * s <= top || y >= top + STRIP_ROWS)
        return;
    for (; *text && x + 8 * s <= PANEL_W; text++, x += 8 * s) {
        unsigned char c = (unsigned char)*text;
        if (c < FONT8X8_FIRST || c > FONT8X8_LAST)
            continue;
        const uint8_t *glyph = font8x8[c - FONT8X8_FIRST];
        for (int r = 0; r < 8; r++) {
            for (int dy = 0; dy < s; dy++) {
                int py = y + r * s + dy - top;
                if (py < 0 || py >= STRIP_ROWS)
                    continue;
                uint16_t *row = strip + (size_t)py * PANEL_W + x;
                uint8_t bits = glyph[r];
                for (int col = 0; bits; col++, bits >>= 1)
                    if (bits & 1u)
                        for (int dx = 0; dx < s; dx++)
                            row[col * s + dx] = colour;
            }
        }
    }
}

/* The splash is made for this screen's picture (tools/make_splash.py). */
_Static_assert(SPLASH_W == PANEL_W && SPLASH_H == PANEL_H, "the splash is not the picture's size");

/* The splash's status line: its row (under the shelf, which ends at
   row 297) and its colour (the strap-line's). */
#define SPLASH_STATUS_Y 300
/* The status line's colour. */
#define SPLASH_STATUS COLOUR(214u, 222u, 234u)

/* The splash's palette in the panel's pixel format (made at the top of
   each splash). */
static uint16_t splash_colours[SPLASH_COLOURS];
/* Where the splash's codes are up to: the strips are drawn top to
   bottom, each going on from the one before. */
static const uint8_t *splash_code;
/* Where /grab's drawing of the splash is up to (its own: core 0's). */
static const uint8_t *grab_code;

/* Draws the splash's rows of the strip whose first row is top
   (splash_restouch.h, run-length codes from flash); *pos is where the
   codes are up to (core 1's own, or /grab's - delivery 22). */
static void draw_splash_strip(uint16_t *strip, int top, const uint8_t **pos) {
    if (top == 0) {
        for (int i = 0; i < SPLASH_COLOURS; i++)
            splash_colours[i] = COLOUR(splash_palette[i][0], splash_palette[i][1], splash_palette[i][2]);
        *pos = splash_codes;
    }
    const uint8_t *code = *pos;
    for (int y = 0; y < STRIP_ROWS && top + y < SPLASH_H; y++) {
        uint16_t *row = strip + (size_t)y * PANEL_W;
        for (int x = 0; x < SPLASH_W;) {
            int run = code[0];
            uint16_t colour = splash_colours[code[1]];
            code += 2;
            for (int k = 0; k < run; k++)
                row[x + k] = colour;
            x += run;
        }
    }
    *pos = code;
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

/* Draws the speed graph's part in the strip whose first row is top
   (screen_set_graph): the labels (the font 1 x - there is little room
   under the lines here) over its ends, a bar for each column - its
   height the bar's 0 - 255 of the graph's - and a base line. */
static void draw_graph_strip(uint16_t *strip, int top) {
    const int s = 2;
    int x0 = 8 * s, x1 = PANEL_W - 8 * s;
    int ytop = 8 * s + SCREEN_LINES * 12 * s + 4;   /* under the lines */
    int ybase = PANEL_H - 4;
    int ybars = ytop + 10;               /* under the labels */
    if (ybase - ybars < 8 || bars_n_now <= 0 || top >= ybase + 2 || top + STRIP_ROWS <= ytop)
        return;
    draw_text(strip, top, x0, ytop, 1, labels_now[0], WHITE);
    int rlen = (int)strlen(labels_now[1]);
    draw_text(strip, top, x1 - rlen * 8, ytop, 1, labels_now[1], WHITE);
    int w = x1 - x0, h = ybase - ybars;
    for (int c = 0; c < w; c++) {
        int v;
        uint8_t kind;
        column_bar(c, w, &v, &kind);
        int bh = (v * h + 127) / 255;
        uint16_t colour = graph_colours[kind & 3u];
        if (bh < 3 && kind != GRAPH_PLAIN)
            bh = 3;                      /* a hole's colour still seen */
        for (int y = ybase - bh; y < ybase; y++)
            if (y >= top && y < top + STRIP_ROWS)
                strip[(size_t)(y - top) * PANEL_W + (size_t)(x0 + c)] = colour;
    }
    for (int y = ybase; y < ybase + 2; y++)
        if (y >= top && y < top + STRIP_ROWS)
            for (int x = x0; x < x1; x++)
                strip[(size_t)(y - top) * PANEL_W + (size_t)x] = WHITE;
}

/* Fills the part of a box of the picture (rows y0 - y1 - 1, columns x0 -
   x1 - 1) that falls in the strip whose first row is top. */
static void fill_box(uint16_t *strip, int top, int y0, int y1, int x0, int x1, uint16_t colour) {
    for (int y = y0 > top ? y0 : top; y < y1 && y < top + STRIP_ROWS; y++)
        for (int x = x0; x < x1; x++)
            strip[(size_t)(y - top) * PANEL_W + (size_t)x] = colour;
}

/* Draws the strip's part of a QR code's picture (screen_qr): its lines
   centred, the code on white between them, its modules as large as fit. */
static void draw_qr_strip(uint16_t *strip, int top) {
    static const uint16_t line_y[4] = {6, 28, 274, 297};
    fill_rows(strip, 0, STRIP_ROWS, BLACK);
    for (int i = 0; i < 4; i++) {
        int x = (PANEL_W - (int)strlen(lines_now[i]) * 16) / 2;
        draw_text(strip, top, x > 0 ? x : 0, line_y[i], 2, lines_now[i], WHITE);
    }
    int m = 222 / (qr_size_now + 8);     /* a module, with four of white at each side */
    int side = m * (qr_size_now + 8);
    int x0 = (PANEL_W - side) / 2, y0 = 48 + (222 - side) / 2;
    fill_box(strip, top, y0, y0 + side, x0, x0 + side, WHITE);
    for (int y = 0; y < qr_size_now; y++)
        for (int x = 0; x < qr_size_now; x++)
            if (qr_now[y] >> x & 1u)
                fill_box(strip, top, y0 + (y + 4) * m, y0 + (y + 5) * m, x0 + (x + 4) * m, x0 + (x + 5) * m,
                         BLACK);
}

/* Draws the strip whose first picture row is top: black, the part of
   the band (when band is set; it moves with n) that falls in it, the
   lines' parts - the same picture as the Presto's at 480 wide. */
static void draw_strip(uint16_t *strip, int top, bool band, uint32_t n, const uint8_t **pos) {
    const int s = 2;
    if (splash_now && !band) {
        draw_splash_strip(strip, top, pos);
        if (n_now > 0) {                 /* the status, centred under the shelf */
            int len = (int)strlen(lines_now[0]);
            int x = (PANEL_W - len * 8 * s) / 2;
            draw_text(strip, top, x > 0 ? x : 0, SPLASH_STATUS_Y, s, lines_now[0], SPLASH_STATUS);
        }
        return;
    }
    if (qr_size_now > 0 && !band) {
        draw_qr_strip(strip, top);
        return;
    }
    if (paint_now && !band) {
        const screen_canvas_t on = {strip, PANEL_W, top, top + STRIP_ROWS};
        fill_rows(strip, 0, STRIP_ROWS, BLACK);
        paint_now(&on);
        return;
    }
    fill_rows(strip, 0, STRIP_ROWS, BLACK);
    if (band) {
        int bh = PANEL_H / 8;
        int by = (int)((n * 7u) % (uint32_t)(PANEL_H - bh));
        int y0 = by > top ? by - top : 0;
        int y1 = by + bh - top < STRIP_ROWS ? by + bh - top : STRIP_ROWS;
        if (y0 < y1)
            fill_rows(strip, y0, y1, band_colours[n % 4u]);
    }
    for (int i = 0; i < n_now; i++)
        draw_text(strip, top, 8 * s, 8 * s + i * 12 * s, s, lines_now[i], WHITE);
    if (bars_n_now > 0)
        draw_graph_strip(strip, top);
}

/* Waits until the DMA has given the SPI the last strip. */
static void wait_dma(void) {
    dma_channel_wait_for_finish_blocking(dma_ch);
}

/* Starts sending a strip (its first picture row top): the bus taken,
   the panel's window set to the strip's rows, the pixels started by DMA
   (c: the DMA's set-up). */
static void strip_start(const uint16_t *strip, int top, const dma_channel_config *c) {
    int bottom = top + STRIP_ROWS - 1;
    bus_take();
    lcd_command_data(0x2A, 4, (const uint8_t[]){0x00, 0x00, (PANEL_W - 1) >> 8, (PANEL_W - 1) & 0xFF});
    lcd_command_data(0x2B, 4, (const uint8_t[]){(uint8_t)(top >> 8), (uint8_t)(top & 0xFF),
                                                (uint8_t)(bottom >> 8), (uint8_t)(bottom & 0xFF)});
    lcd_command(0x2C);                   /* memory write: the pixels follow */
    gpio_put(PIN_DC, 1);
    gpio_put(PIN_CS, 0);
    dma_channel_configure(dma_ch, c, &spi_get_hw(LCD_SPI)->dr, strip, sizeof strips[0], true);
}

/* Ends a strip started: its DMA done, the panel deselected, the bus
   given back. */
static void strip_end(void) {
    wait_dma();
    while (spi_is_busy(LCD_SPI))
        tight_loop_contents();
    gpio_put(PIN_CS, 1);
    bus_give();
}

/* Draws and sends a whole picture, strip after strip - each drawn while
   the one before goes out by DMA, each sent on its own so the card may
   use the bus between two (delivery 47); and between two strips core 1
   reads the card ahead for a stream (delivery 48: once a picture, in
   DRAW a book fell to 0.3 MB/s - 10 pictures a second, a 32 KB slot
   each - the owner 18:24 "The draw caused the speed to plummet"). The
   card first: a stream slows the drawing, not the drawing the stream. Of a
   picture drawn by who asked (screen_paint) only the strips with the rows
   wanted. */
static void send_picture(bool band, uint32_t n) {
    dma_channel_config c = dma_channel_get_default_config(dma_ch);
    channel_config_set_transfer_data_size(&c, DMA_SIZE_8);
    channel_config_set_read_increment(&c, true);
    channel_config_set_write_increment(&c, false);
    channel_config_set_dreq(&c, spi_get_dreq(LCD_SPI, true));
    bool part = paint_now && !band;
    int from = part ? paint_y0 / STRIP_ROWS : 0, to = part ? (paint_y1 + STRIP_ROWS - 1) / STRIP_ROWS : STRIPS;
    if (from >= to)
        return;
    for (int i = from; i < to; i++) {
        uint16_t *strip = strips[i & 1];
        draw_strip(strip, i * STRIP_ROWS, band, n, &splash_code);   /* the other one is going out */
        if (i > from)
            strip_end();
#if CARD
        card_core1_step();               /* the bus free: a slot read ahead, if one is wanted */
#endif
        strip_start(strip, i * STRIP_ROWS, &c);
    }
    strip_end();
    frames_fed = frames_fed + 1u;
}

/* ---- core 1 --------------------------------------------------------------- */

/* Does core 0's last ask: the lines taken, the mode set (OFF: the
   backlight off, nothing sent; else a picture sent, then the backlight
   on). */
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
    if (mode != SCREEN_DRAW)
        mode = mode == SCREEN_OFF ? SCREEN_OFF : SCREEN_STILL;   /* no HALF here */

    if (mode == SCREEN_OFF) {
        backlight(false);
    } else {
        send_picture(mode == SCREEN_DRAW, (*n)++);
        backlight(true);
    }
    mode_now = mode;
    __dmb();
    done_gen = gen;
    __sev();
}

/* Core 1: sets the panel up, says so to core 0, then does its asks,
   reads the card ahead for core 0 when a stream is going (delivery 47,
   as the Presto's) and, in DRAW, draws and sends picture after
   picture. */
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
        if (mode_now == SCREEN_DRAW) {
            core1_at = CORE1_AT_DRAW;
            send_picture(true, n++);
            frames_drawn = frames_drawn + 1u;
        } else if (!worked) {
            core1_at = CORE1_AT_WAIT;
            __wfe();                     /* woken by core 0 */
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

/* Starts the screen (screen.h): core 1 launched, its answer and first
   picture waited for. */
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

/* /grab's strip: drawn again from what the panel was last asked to show
   (it cannot be read back through the shift registers). */
static uint16_t grab_strip[PANEL_W * STRIP_ROWS] __attribute__((aligned(4)));
/* The first row of the strip in grab_strip (-1: none drawn yet). */
static int grab_top = -1;

/* The picture's size (screen.h). */
void screen_grab_size(int *w, int *h) {
    *w = PANEL_W;
    *h = PANEL_H;
}

/* A row of the picture, drawn again strip by strip (screen.h). */
void screen_grab_row(int y, uint8_t *rgb) {
    if (y < 0 || y >= PANEL_H)
        return;
    int top = (y / STRIP_ROWS) * STRIP_ROWS;
    if (top != grab_top || y == 0) {
        if (top > 0 && grab_top != top - STRIP_ROWS)   /* the splash needs the strips in order */
            for (int t = 0; t < top; t += STRIP_ROWS)
                draw_strip(grab_strip, t, mode_now == SCREEN_DRAW, 0, &grab_code);
        draw_strip(grab_strip, top, mode_now == SCREEN_DRAW, 0, &grab_code);
        grab_top = top;
    }
    const uint16_t *row = grab_strip + (size_t)(y - top) * PANEL_W;
    for (int x = 0; x < PANEL_W; x++)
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

/* OFF, STILL and DRAW; no HALF - the panel keeps its own picture
   (screen.h). */
bool screen_has_mode(screen_mode_t mode) {
    return mode == SCREEN_OFF || mode == SCREEN_STILL || mode == SCREEN_DRAW;
}

/* The ResTouch's screen with its SPI speed (screen.h). */
const char *screen_name(void) {
    return name_text[0] ? name_text : "ResTouch 3.5 480 x 320 (ILI9488, SPI)";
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

/* The pictures sent so far (screen.h). */
uint32_t screen_frames_fed(void) {
    return frames_fed;
}
