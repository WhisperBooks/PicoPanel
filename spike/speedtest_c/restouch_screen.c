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
   strips are 60 KB, so the Pico 2 W (520 KB, no PSRAM) has room. */

#include <stdio.h>
#include <string.h>

#include "pico/stdlib.h"
#include "pico/multicore.h"
#include "hardware/dma.h"
#include "hardware/spi.h"
#include "hardware/sync.h"

#include "screen.h"
#include "font8x8.h"

/* The panel's width in pixels (landscape). */
#define PANEL_W 480
/* The panel's height in pixels. */
#define PANEL_H 320
/* Lines in a strip: the picture is drawn and sent PANEL_H / STRIP_ROWS
   strips at a time. */
#define STRIP_ROWS 32
/* How many strips make the picture. */
#define STRIPS (PANEL_H / STRIP_ROWS)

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
/* The backlight (high: on). */
#define PIN_BL 13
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
/* The screen's name with its SPI speed, for screen_name(). */
static char name_text[64];

/* Whole pictures drawn by core 1 since the start (DRAW). */
static volatile uint32_t frames_drawn;
/* Whole pictures sent to the panel since the start. */
static volatile uint32_t frames_fed;

/* What core 0 asked for last: the mode. */
static volatile screen_mode_t asked_mode;
/* What core 0 asked for last: the lines. */
static char asked_lines[SCREEN_LINES][SCREEN_LINE_LEN];
/* What core 0 asked for last: how many lines. */
static volatile int asked_n;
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

/* ---- the panel (core 1) -------------------------------------------------- */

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
    gpio_put(PIN_DC, 1);

    spi_hz = spi_init(LCD_SPI, LCD_SPI_HZ);
    spi_set_format(LCD_SPI, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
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
    lcd_command_data(0x36, 1, (const uint8_t[]){0x28});           /* MADCTL */
    lcd_command_data(0xE0, 15, (const uint8_t[]){0x00, 0x13, 0x18, 0x04, 0x0F, 0x06, 0x3a, 0x56,
                                                 0x4d, 0x03, 0x0a, 0x06, 0x30, 0x3e, 0x0f});
    lcd_command_data(0xE1, 15, (const uint8_t[]){0x00, 0x13, 0x18, 0x01, 0x11, 0x06, 0x38, 0x34,
                                                 0x4d, 0x06, 0x0d, 0x0b, 0x31, 0x37, 0x0f});
    lcd_command_data(0x3A, 1, (const uint8_t[]){0x55});           /* 16 bits a pixel */
    lcd_command(0x11);                   /* sleep out */
    sleep_ms(120);
    lcd_command(0x29);                   /* display on */
    lcd_command_data(0xB6, 2, (const uint8_t[]){0x00, 0x02});     /* scan: landscape */
    lcd_command_data(0x36, 1, (const uint8_t[]){0x28});           /* MADCTL: MV, RGB */
    sleep_ms(20);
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

/* Draws the strip whose first picture row is top: black, the part of
   the band (when band is set; it moves with n) that falls in it, the
   lines' parts - the same picture as the Presto's at 480 wide. */
static void draw_strip(uint16_t *strip, int top, bool band, uint32_t n) {
    const int s = 2;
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
}

/* Waits until the DMA has given the SPI the last strip. */
static void wait_dma(void) {
    dma_channel_wait_for_finish_blocking(dma_ch);
}

/* Draws and sends a whole picture: the panel's window set to all of it,
   then strip after strip - each drawn while the one before goes out by
   DMA. */
static void send_picture(bool band, uint32_t n) {
    lcd_command_data(0x2A, 4, (const uint8_t[]){0x00, 0x00, (PANEL_W - 1) >> 8, (PANEL_W - 1) & 0xFF});
    lcd_command_data(0x2B, 4, (const uint8_t[]){0x00, 0x00, (PANEL_H - 1) >> 8, (PANEL_H - 1) & 0xFF});
    lcd_command(0x2C);                   /* memory write: the pixels follow */
    gpio_put(PIN_DC, 1);
    gpio_put(PIN_CS, 0);

    dma_channel_config c = dma_channel_get_default_config(dma_ch);
    channel_config_set_transfer_data_size(&c, DMA_SIZE_8);
    channel_config_set_read_increment(&c, true);
    channel_config_set_write_increment(&c, false);
    channel_config_set_dreq(&c, spi_get_dreq(LCD_SPI, true));
    for (int i = 0; i < STRIPS; i++) {
        uint16_t *strip = strips[i & 1];
        draw_strip(strip, i * STRIP_ROWS, band, n);   /* the other one is going out */
        wait_dma();
        dma_channel_configure(dma_ch, &c, &spi_get_hw(LCD_SPI)->dr, strip,
                              sizeof strips[0], true);
    }
    wait_dma();
    while (spi_is_busy(LCD_SPI))
        tight_loop_contents();
    gpio_put(PIN_CS, 1);
    while (spi_is_readable(LCD_SPI))     /* what came back: thrown away */
        (void)spi_get_hw(LCD_SPI)->dr;
    spi_get_hw(LCD_SPI)->icr = SPI_SSPICR_RORIC_BITS;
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
    if (mode != SCREEN_DRAW)
        mode = mode == SCREEN_OFF ? SCREEN_OFF : SCREEN_STILL;   /* no HALF here */

    if (mode == SCREEN_OFF) {
        gpio_put(PIN_BL, 0);
    } else {
        send_picture(mode == SCREEN_DRAW, (*n)++);
        gpio_put(PIN_BL, 1);
    }
    mode_now = mode;
    __dmb();
    done_gen = gen;
    __sev();
}

/* Core 1: sets the panel up, says so to core 0, then does its asks and,
   in DRAW, draws and sends picture after picture. */
static void core1_main(void) {
    uint32_t n = 0;
    bool ok = screen_setup();
    multicore_fifo_push_blocking(ok ? 1u : 0u);
    if (!ok)
        return;
    for (;;) {
        if (asked_gen != done_gen)
            do_ask(&n);
        if (mode_now == SCREEN_DRAW) {
            send_picture(true, n++);
            frames_drawn = frames_drawn + 1u;
        } else {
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
bool screen_start(const char lines[][SCREEN_LINE_LEN], int n) {
    ask(SCREEN_STILL, lines, n);         /* core 1 does it once it is up */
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

/* The pictures sent so far (screen.h). */
uint32_t screen_frames_fed(void) {
    return frames_fed;
}
