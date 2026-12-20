/* touch.c - the two touch panels (touch.h). NOT product code.

   THE PRESTO'S CHIP: at I2C address 0x48, its first register the mode, then
   the gesture, how many fingers, and six bytes a finger - as Pimoroni's own
   driver reads it (modules/py_frozen/touch.py of github.com/pimoroni/presto,
   read 2026-12-19; not their code). They call it an FT6236, whose address is
   0x38 as a rule: so the chip's own number is said in the log.
   THE RESTOUCH'S: an XPT2046, chip select GPIO 16, GPIO 17 low while the foils
   touch (Waveshare's wiki). */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pico/stdlib.h"

#include "touch.h"
#include "screen.h"
#include "store.h"

#ifndef SCREEN_PRESTO
#define SCREEN_PRESTO 0
#endif
#ifndef RESTOUCH_ROTATE_180
/* 1: the picture turned 180 degrees (restouch_screen.c). */
#define RESTOUCH_ROTATE_180 0
#endif

/* The panel is read this often, in ms. */
#define TOUCH_EVERY_MS 8u
/* The same while nothing but a touch that lights the screen is waited for
   (touch_slow; delivery 98): the Presto's two readings before a touch counts
   are then 50 ms - a tap is longer. The ResTouch's foils are asked only while
   their line says "touched", and five readings must agree: as often as ever. */
#if SCREEN_PRESTO
#define TOUCH_SLOW_MS 25u
#else
#define TOUCH_SLOW_MS TOUCH_EVERY_MS
#endif
/* The Presto's chip, when it has not answered BAD_AFTER times in a row, is
   asked only this often, in ms, until it answers (delivery 98): the panel is
   read all the time now, a book being sent or not, and an I2C exchange that
   times out holds the main loop for TOUCH_US each time. Not the ResTouch's: a
   reading not to be used is there a finger pressed lightly, not a dead chip. */
#if SCREEN_PRESTO
#define TOUCH_DEAD_MS 250u
#else
#define TOUCH_DEAD_MS TOUCH_EVERY_MS
#endif
/* Good readings before a touch counts, and readings with none before it is
   over: a foil bounces, and a chip now and then does not answer. */
#define DOWN_AFTER 2
/* As said. */
#define UP_AFTER 3
/* Readings not to be used, in a row, after which it is over too: a chip that
   answers no more. */
#define BAD_AFTER 40
/* Good readings held back before they are given out (delivery 90): what is
   given out is this many readings old, and the last ones of a touch never are.
   The foils' last numbers before they part can be anything - on the owner's
   ResTouch (2026-12-20) the proof of a calibration, read from the last one,
   lay in the corner twice, 159 and 106 pixels off, with the four crosses'
   middles within 3. HOW MANY READINGS ARE SPOILT SO IS NOT KNOWN: three is a
   guess (24 ms; a touch shorter than 40 ms is not felt), and touch_trail puts
   what the panel says into the log. The Presto's glass needs none ("seemed
   fine with finger"). */
#if SCREEN_PRESTO
#define HOLD_BACK 0
#else
#define HOLD_BACK 3
#endif
/* Good readings kept for the log as they came, the held back too. */
#define TRAIL 6

/* The chip answered touch_start. */
static bool found;
/* When the panel was last read, in ms. */
static uint32_t read_ms;
/* How often it is read now, in ms (touch_slow). */
static uint32_t every_ms = TOUCH_EVERY_MS;
/* It is touched. */
static bool down;
/* Good readings in a row, and readings with no touch in a row. */
static int hits, misses;
/* Readings not to be used, in a row. */
static int spoilt;
/* The reading given out, in the panel's numbers: HOLD_BACK good ones old. */
static int raw_x, raw_y;
/* The last good readings, the newest first. */
static int late[HOLD_BACK + 1][2];
/* The last good readings as they came, with what they were pressed with (the
   Presto's: none), and how many were put in: for the log, to see what a panel
   says as it is let go. */
static struct {
    /* Where, in the panel's numbers. */
    int16_t x, y;
    /* The two pressures. */
    int16_t z1, z2;
} trail[TRAIL];
/* As said. */
static uint32_t trailed;
/* Readings since touch_start: good ones, and those thrown away. */
static uint32_t goods, bads;

/* What a reading came to. */
typedef enum {
    /* Nothing touches the panel. */
    READ_NONE = 0,
    /* Something does: where, is in the arguments. */
    READ_GOOD,
    /* Something may, but the reading is not to be used. */
    READ_BAD
} read_t;

#if SCREEN_PRESTO
/* ---- the Presto's: I2C ------------------------------------------------------ */

#include "hardware/i2c.h"

/* The I2C it is on. */
#define TOUCH_I2C i2c1
/* Its address there. */
#define TOUCH_ADDR 0x48
/* The I2C's clock. */
#define TOUCH_HZ 400000u
/* The longest one exchange may take, in us: a chip that holds the wires does
   not hold the main loop. */
#define TOUCH_US 3000u
/* Registers: the first of the touches, the chip's number, its firmware's, its
   maker's. */
#define REG_TOUCHES 0x00
/* As said. */
#define REG_CHIP 0xA3
/* As said. */
#define REG_FIRMWARE 0xA6
/* As said. */
#define REG_MAKER 0xA8
/* The panel's pixels in one of the picture's: 480 over 240. */
#define PIXELS_IN_ONE 2

/* Times the chip's "touched" line was low, and high, at a touch: whether it
   can be waited for. */
static uint32_t line_low, line_high;

/* Reads n registers from reg on. */
static bool read_regs(uint8_t reg, uint8_t *to, size_t n) {
    return i2c_write_timeout_us(TOUCH_I2C, TOUCH_ADDR, &reg, 1, true, TOUCH_US) == 1 &&
           i2c_read_timeout_us(TOUCH_I2C, TOUCH_ADDR, to, n, false, TOUCH_US) == (int)n;
}

/* Sets the wires up and asks the chip who it is. */
static bool chip_start(void) {
    i2c_init(TOUCH_I2C, TOUCH_HZ);
    gpio_set_function(PRESTO_TOUCH_SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(PRESTO_TOUCH_SCL_PIN, GPIO_FUNC_I2C);
    gpio_pull_up(PRESTO_TOUCH_SDA_PIN);
    gpio_pull_up(PRESTO_TOUCH_SCL_PIN);
    gpio_init(PRESTO_TOUCH_INT_PIN);
    gpio_pull_up(PRESTO_TOUCH_INT_PIN);
    uint8_t chip = 0, firmware = 0, maker = 0, first[3];
    bool ok = read_regs(REG_TOUCHES, first, sizeof first);
    if (!ok) {                           /* its reset pulled, then asked once more */
        gpio_init(PRESTO_TOUCH_RESET_PIN);
        gpio_set_dir(PRESTO_TOUCH_RESET_PIN, GPIO_OUT);
        gpio_put(PRESTO_TOUCH_RESET_PIN, 0);
        sleep_ms(10);
        gpio_put(PRESTO_TOUCH_RESET_PIN, 1);
        sleep_ms(300);
        ok = read_regs(REG_TOUCHES, first, sizeof first);
        printf("touch: the chip did not answer; after a reset it %s\n", ok ? "does" : "does not either");
    }
    if (!ok)
        return false;
    read_regs(REG_CHIP, &chip, 1);
    read_regs(REG_FIRMWARE, &firmware, 1);
    read_regs(REG_MAKER, &maker, 1);
    printf("touch: the Presto's chip answers at 0x%02x - chip 0x%02x, firmware 0x%02x, maker 0x%02x\n", TOUCH_ADDR,
           chip, firmware, maker);
    return true;
}

/* One reading, in the picture's pixels. */
static read_t chip_read(int *x, int *y) {
    uint8_t r[7];                        /* mode, gesture, how many, then the first finger's place */
    if (!read_regs(REG_TOUCHES, r, sizeof r))
        return READ_BAD;
    int fingers = r[2] & 0x0F;
    if (fingers < 1 || fingers > 2 || r[3] >> 6 == 1)   /* 1: just lifted */
        return READ_NONE;
    if (gpio_get(PRESTO_TOUCH_INT_PIN))
        line_high++;
    else
        line_low++;
    *x = ((r[3] & 0x0F) << 8 | r[4]) / PIXELS_IN_ONE;
    *y = ((r[5] & 0x0F) << 8 | r[6]) / PIXELS_IN_ONE;
    return READ_GOOD;
}

/* Nothing to calibrate. */
bool touch_learns(void) {
    return false;
}

#else
/* ---- the ResTouch's: SPI ---------------------------------------------------- */

#include "hardware/spi.h"

#include "card.h"

/* The SPI it is on, with the LCD and the card. */
#define TOUCH_SPI spi1
/* Its clock: the chip takes 2.5 MHz at most at this voltage. */
#define TOUCH_HZ 2000000u
/* Its chip select (low: selected); made an output by restouch_screen.c. */
#define PIN_TP_CS 16
/* Low while the foils touch. */
#define PIN_TP_IRQ 17
/* What is asked of it: the two places and the two pressures, 12 bits, the
   "touched" line on between two readings. */
#define ASK_X 0xD0
/* As said. */
#define ASK_Y 0x90
/* As said. */
#define ASK_Z1 0xB0
/* As said. */
#define ASK_Z2 0xC0
/* Readings of each place in one go, and how far the middle ones may lie apart
   (of 4096): a foil just pressed, or let go, gives any number. */
#define TIMES 7
/* As said. */
#define APART 60

/* The pressures at the last good reading: z1 grows, z2 shrinks as it is
   pressed harder. For the log. */
static int last_z1, last_z2;
/* A READING WITH LESS PRESSURE THAN THIS IS NO TOUCH (delivery 99): foils that
   do not touch answer 0, 4095 every time, seven times alike, with z1 1 and z2
   4084 - the owner's panel, 49 -, where a finger gives z1 in the hundreds.
   Until 99 such a reading counted when the "touched" line said low before it
   and after it: a line that says so falsely while the LCD or the card clocks
   the wires beside it would be a touch in the corner. The least z1 seen of a
   finger as it left was 92 (cross 4, 49). */
#define PRESSED_Z1 16
/* The line must say "touched" at this many looks in a row before the foils are
   asked the first time (delivery 99): the panel is looked at all the time
   since 98, a book being sent or not, and asking takes the SPI from the card
   and the LCD - not for one false look. 16 ms later felt. */
#define LINE_LOWS 3
/* How many looks in a row it has said so, up to LINE_LOWS. */
static int line_lows;
/* A LINE THAT GOES ON SAYING "TOUCHED" WITH NO PRESSURE TO BEAR IT OUT is asked
   about less often: after this many such readings in a row, only at every
   FALSE_SKIP-th look (a quarter of a second) until one has pressure or the line
   lets go - four readings a second, not 125, taken from the card and the LCD. */
#define FALSE_AFTER 5
/* As said. */
#define FALSE_SKIP 30
/* Such readings in a row, up to FALSE_AFTER, and looks passed over since the
   last. */
static int falses, skips;

/* Asks the chip for one number. The bus is taken, the chip selected. */
static int ask_chip(uint8_t what) {
    const uint8_t out[3] = {what, 0, 0};
    uint8_t in[3];
    spi_write_read_blocking(TOUCH_SPI, out, in, sizeof out);
    return (in[1] << 8 | in[2]) >> 3 & 0x0FFF;
}

/* Two numbers compared, for qsort. */
static int by_size(const void *a, const void *b) {
    return *(const int *)a - *(const int *)b;
}

/* Sets the "touched" line up. The chip has no number of its own to ask. */
static bool chip_start(void) {
    gpio_init(PIN_TP_IRQ);
    gpio_pull_up(PIN_TP_IRQ);
    int32_t map[STORE_TOUCH];
    printf("touch: the ResTouch's foils - %s\n", store_touch(map) ? "calibrated" : "to be calibrated");
    return true;
}

/* One reading, in the chip's numbers. The bus is taken from the LCD and the
   card for a quarter of a millisecond, and only when the foils touch. */
static read_t chip_read(int *x, int *y) {
    if (gpio_get(PIN_TP_IRQ)) {
        line_lows = falses = skips = 0;
        return READ_NONE;
    }
    if (line_lows < LINE_LOWS && ++line_lows < LINE_LOWS && !down && hits == 0)
        return READ_NONE;                /* not yet for long enough - a touch that goes on is asked at once */
    if (falses >= FALSE_AFTER && !down && ++skips < FALSE_SKIP)
        return READ_NONE;                /* it has said so falsely for a while: now and then only */
    skips = 0;
    int xs[TIMES], ys[TIMES];
    card_bus_take();
    spi_set_format(TOUCH_SPI, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
    spi_set_baudrate(TOUCH_SPI, TOUCH_HZ);
    gpio_put(PIN_TP_CS, 0);
    (void)ask_chip(ASK_X);               /* the first is the foils settling, and the card letting go of the wire */
    for (int i = 0; i < TIMES; i++) {
        xs[i] = ask_chip(ASK_X);
        ys[i] = ask_chip(ASK_Y);
    }
    int z1 = ask_chip(ASK_Z1), z2 = ask_chip(ASK_Z2);
    gpio_put(PIN_TP_CS, 1);
    card_bus_give();                     /* its clock put back: the receive FIFO is empty, all was read */
    if (gpio_get(PIN_TP_IRQ))            /* let go meanwhile */
        return READ_BAD;
    qsort(xs, TIMES, sizeof xs[0], by_size);
    qsort(ys, TIMES, sizeof ys[0], by_size);
    if (xs[TIMES - 2] - xs[1] > APART || ys[TIMES - 2] - ys[1] > APART)
        return READ_BAD;
    if (z1 < PRESSED_Z1) {               /* nothing presses: the line said so falsely, or the foils part */
        if (falses < FALSE_AFTER)
            falses++;
        return READ_BAD;
    }
    falses = 0;
    *x = xs[TIMES / 2];
    *y = ys[TIMES / 2];
    last_z1 = z1;
    last_z2 = z2;
    trail[trailed % TRAIL].z1 = (int16_t)z1;   /* touch_poll puts the place there */
    trail[trailed % TRAIL].z2 = (int16_t)z2;
    return READ_GOOD;
}

/* Its numbers are no pixels. */
bool touch_learns(void) {
    return true;
}
#endif

/* ---- both ------------------------------------------------------------------- */

/* Looks for the chip (touch.h). */
bool touch_start(void) {
    if (!found)
        found = chip_start();
    every_ms = TOUCH_EVERY_MS;
    down = false;
    hits = misses = spoilt = 0;
    goods = bads = 0;
    return found;
}

/* Less often, or as ever (touch.h). */
void touch_slow(bool slow) {
    every_ms = slow ? TOUCH_SLOW_MS : TOUCH_EVERY_MS;
}

/* Reads the panel (touch.h). */
void touch_poll(void) {
    uint32_t now = to_ms_since_boot(get_absolute_time());
    uint32_t every = spoilt >= BAD_AFTER && TOUCH_DEAD_MS > every_ms ? TOUCH_DEAD_MS : every_ms;
    if (!found || now - read_ms < every)
        return;
    read_ms = now;
    int x = 0, y = 0;
    switch (chip_read(&x, &y)) {
    case READ_GOOD:
        goods++;
        misses = spoilt = 0;
        trail[trailed % TRAIL].x = (int16_t)x;
        trail[trailed % TRAIL].y = (int16_t)y;
        trailed++;
        for (int i = HOLD_BACK; i > 0; i--) {
            late[i][0] = late[i - 1][0];
            late[i][1] = late[i - 1][1];
        }
        late[0][0] = x;
        late[0][1] = y;
        if (++hits > HOLD_BACK) {        /* so many since the last gap: the oldest of them */
            raw_x = late[HOLD_BACK][0];
            raw_y = late[HOLD_BACK][1];
        }
        if (hits >= DOWN_AFTER + HOLD_BACK)
            down = true;
        break;
    case READ_BAD:                       /* neither: the touch goes on where it was, if it does */
        bads++;
        hits = down ? hits : 0;
        if (++spoilt >= BAD_AFTER)
            down = false;
        break;
    default:
        hits = spoilt = 0;
        if (++misses >= UP_AFTER)
            down = false;
    }
}

/* Where, in the panel's numbers (touch.h). */
bool touch_raw(int *x, int *y) {
    *x = raw_x;
    *y = raw_y;
    return down;
}

/* A calibration is wanted (touch.h). */
bool touch_blind(void) {
    int32_t map[STORE_TOUCH];
    return touch_learns() && !store_touch(map);
}

/* A calibration's numbers: three for x, three for y - so much for each of the
   chip's x, for each of its y, and to begin with, in 65536ths of a pixel -,
   which turns, swaps and stretches as the panel needs; and whether the picture
   was turned 180 degrees then. */
#define MAP_ONE 65536

/* One of the panel's numbers as the picture's pixels (touch.h). */
bool touch_map(int from_x, int from_y, int *x, int *y) {
    int rx = from_x, ry = from_y, w, h;
    screen_grab_size(&w, &h);
    if (touch_learns()) {
        int32_t map[STORE_TOUCH];
        if (!store_touch(map))
            return false;
        rx = (int)(((int64_t)map[0] * from_x + (int64_t)map[1] * from_y + map[2] + MAP_ONE / 2) / MAP_ONE);
        ry = (int)(((int64_t)map[3] * from_x + (int64_t)map[4] * from_y + map[5] + MAP_ONE / 2) / MAP_ONE);
        if (map[6] != RESTOUCH_ROTATE_180) {   /* another build's: the picture has been turned since */
            rx = w - 1 - rx;
            ry = h - 1 - ry;
        }
    }
    *x = rx < 0 ? 0 : rx >= w ? w - 1 : rx;
    *y = ry < 0 ? 0 : ry >= h ? h - 1 : ry;
    return true;
}

/* Where, in the picture's pixels (touch.h). */
bool touch_at(int *x, int *y) {
    int rx, ry;
    bool now = touch_raw(&rx, &ry);
    return touch_map(rx, ry, x, y) && now;
}

/* Solves three equations with three unknowns: m's rows, the last number of
   each what it comes to. False when they have no one answer. */
static bool solve3(double m[3][4], double out[3]) {
    for (int c = 0; c < 3; c++) {
        int best = c;
        for (int r = c + 1; r < 3; r++)
            if ((m[r][c] < 0 ? -m[r][c] : m[r][c]) > (m[best][c] < 0 ? -m[best][c] : m[best][c]))
                best = r;
        for (int k = 0; k < 4; k++) {
            double t = m[c][k];
            m[c][k] = m[best][k];
            m[best][k] = t;
        }
        if (m[c][c] < 1e-6 && m[c][c] > -1e-6)
            return false;
        for (int r = 0; r < 3; r++) {
            if (r == c)
                continue;
            double f = m[r][c] / m[c][c];
            for (int k = c; k < 4; k++)
                m[r][k] -= f * m[c][k];
        }
    }
    for (int c = 0; c < 3; c++)
        out[c] = m[c][3] / m[c][c];
    return true;
}

/* The most a place may be off what the others say, in pixels: more, and one was
   touched beside its cross. */
#define LEARN_OFF 10

/* Learns (touch.h): the numbers that fit all the places best (least squares).
   The chip's are taken as parts of 4096, so that the sums stay near one. */
bool touch_learn(const int raw[][2], const int want[][2], int n, int *worst) {
    double fit[2][3];
    for (int axis = 0; axis < 2; axis++) {
        double m[3][4];
        memset(m, 0, sizeof m);
        for (int i = 0; i < n; i++) {
            const double v[3] = {raw[i][0] / 4096.0, raw[i][1] / 4096.0, 1.0};
            for (int r = 0; r < 3; r++) {
                for (int c = 0; c < 3; c++)
                    m[r][c] += v[r] * v[c];
                m[r][3] += v[r] * want[i][axis];
            }
        }
        if (n < 3 || !solve3(m, fit[axis]))
            return false;
    }
    double off = 0;                      /* the worst, squared */
    for (int i = 0; i < n; i++) {
        double sum = 0;
        for (int axis = 0; axis < 2; axis++) {
            double d = fit[axis][0] * raw[i][0] / 4096.0 + fit[axis][1] * raw[i][1] / 4096.0 + fit[axis][2] -
                       want[i][axis];
            sum += d * d;
        }
        if (sum > off)
            off = sum;
    }
    int px = 0;
    while ((double)px * px < off && px < 999)
        px++;
    *worst = px;
    if (px > LEARN_OFF)
        return false;
    int32_t map[STORE_TOUCH];
    for (int axis = 0; axis < 2; axis++) {
        for (int c = 0; c < 2; c++)
            map[axis * 3 + c] = (int32_t)(fit[axis][c] / 4096.0 * MAP_ONE);
        map[axis * 3 + 2] = (int32_t)(fit[axis][2] * MAP_ONE);
    }
    map[6] = RESTOUCH_ROTATE_180;
    store_set_touch(map);
    return true;
}

/* For the log (touch.h). */
void touch_trail(char *out, int cap) {
    int n = 0;
    uint32_t have = trailed < TRAIL ? trailed : TRAIL;
    if (cap > 0)
        out[0] = '\0';
    for (uint32_t i = trailed - have; i < trailed && n < cap; i++) {
        int more = snprintf(out + n, (size_t)(cap - n), "%s%d,%d %d/%d", n ? "  " : "", trail[i % TRAIL].x,
                            trail[i % TRAIL].y, trail[i % TRAIL].z1, trail[i % TRAIL].z2);
        if (more < 0)
            return;
        n += more;
    }
}

/* For the log (touch.h). */
void touch_words(char *out, int cap) {
    int n = snprintf(out, (size_t)cap, "%lu readings good, %lu not used", (unsigned long)goods, (unsigned long)bads);
    if (n < 0 || n >= cap)
        return;
#if SCREEN_PRESTO
    snprintf(out + n, (size_t)(cap - n), "; the chip's line low at %lu of them, high at %lu", (unsigned long)line_low,
             (unsigned long)line_high);
#else
    snprintf(out + n, (size_t)(cap - n), "; the last one's pressure %d, %d", last_z1, last_z2);
#endif
}
