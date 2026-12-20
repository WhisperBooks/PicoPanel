/* screen.h - the board's screen for the timing test (notes/spike.md 3.2,
   7). NOT product code. Until delivery 09 this was presto_screen.h.

   Two screens behind the same calls, one per build (CMakeLists.txt):
   - the Presto's (presto_screen.c, SCREEN_PRESTO): a 480 x 480 panel
     that keeps no picture - the chip sends it every frame by PIO and DMA
     from a picture in SRAM;
   - the ResTouch 3.5's (restouch_screen.c, SCREEN_RESTOUCH), for the
     W boards that sit on it: a 480 x 320 ILI9488 that keeps its own
     picture - sent to it over SPI only when it changes.
   Core 1 does all of the screen's work in both, so core 0 is left to the
   WiFi and lwIP as in the test without a screen: what the screen costs
   the sending is what both cores and the DMA share. */

#ifndef SCREEN_H
#define SCREEN_H

#include <stdbool.h>
#include <stdint.h>

/* What the screen does while a timing runs. */
typedef enum {
    /* Nothing sent to the panel, the backlight off. */
    SCREEN_OFF = 0,
    /* One picture; the Presto's panel fed it every frame from SRAM, the
       ResTouch's sent nothing more once it has it. */
    SCREEN_STILL,
    /* The whole picture redrawn by core 1 again and again, as fast as it
       goes (and on the ResTouch, sent over SPI each time). */
    SCREEN_DRAW,
    /* The Presto only: 240 x 240, each pixel shown as 2 x 2; redrawn as
       DRAW. */
    SCREEN_HALF,
    /* How many modes there are. */
    SCREEN_MODES
} screen_mode_t;

/* Lines of text on the screen (8 until delivery 17: two more for the
   read-ahead's waits). */
#define SCREEN_LINES 10
/* Bytes of a line of text, its closing NUL included. */
#define SCREEN_LINE_LEN 32
/* Characters of a line that fit the screen's width: 29 - the picture
   240 wide (the ResTouch's 480 at twice the size), 8 of margin, 8 a
   character (delivery 32 - "30" was written here, and a 30th
   character was cut off). */
#define SCREEN_FIT 29

/* Starts the screen: core 1 launched, the panel set up, showing the
   splash (delivery 17: splash_presto.h / splash_restouch.h, made by
   tools/make_splash.py) in STILL until the first screen_show. Returns
   false when it could not (no PIO room, no DMA channel, core 1 not
   answering) - the reason printed. Called once, before the WiFi is
   started. */
bool screen_start(void);

/* Shows the splash again with a status line under its shelf (delivery
   18: "Starting", "Connecting to WiFi", why it failed - up to 30
   characters, centred), once the ask before is done, and waits until it
   is drawn, up to 2 s. Returns false when core 1 did not answer. */
bool screen_splash(const char *status);

/* Puts the screen in a mode with the lines given (n of them, up to
   SCREEN_LINES) and waits until core 1 has done it and drawn them, up
   to 2 s. Returns false when core 1 did not answer in time. */
bool screen_show(screen_mode_t mode, const char lines[][SCREEN_LINE_LEN], int n);

/* As screen_show, but WITHOUT WAITING (delivery 16 - a download's
   progress, each second): the ask is left for core 1 and false returned
   when the one before is not done yet (this one then dropped). */
bool screen_post(screen_mode_t mode, const char lines[][SCREEN_LINE_LEN], int n);

/* Modules a side of a QR code at most (screen_qr). */
#define SCREEN_QR_MAX 33

/* Shows a QR code, black on white, with two lines of text over it and two
   under it, centred (delivery 68, the WiFi's setup): size modules a side,
   module x of row y dark when bit x of rows[y] is set. In STILL, until the
   next screen_show, screen_post or screen_splash. Waits as screen_show. */
bool screen_qr(const char lines[4][SCREEN_LINE_LEN], const uint64_t *rows, int size);

/* A PICTURE DRAWN BY WHO ASKS FOR IT (delivery 80: the touch test, and the
   keyboard to come): a function that draws with screen_box and screen_text
   (canvas.c) in the picture's own pixels, 0, 0 at its top left
   (screen_grab_size). What it is drawn on - the whole picture, or a strip of
   it: rows y0 to y1 - 1; what falls outside is left out. */
typedef struct {
    /* The pixels of row y0 on: RGB565, the high byte first. */
    uint16_t *pixels;
    /* Pixels in a row. */
    int w;
    /* The first row. */
    int y0;
    /* The row after the last. */
    int y1;
} screen_canvas_t;

/* Draws the picture, or its rows on the canvas, over black. CALLED BY CORE 1,
   on the ResTouch once for each strip - and by core 0 for /grab: it only reads
   what it is to show, which is changed only while screen_ready(). */
typedef void (*screen_paint_fn)(const screen_canvas_t *to);

/* The ask before is done: a next one will not be dropped, and nothing is
   being drawn. */
bool screen_ready(void);

/* Shows paint's picture (STILL); only rows y0 to y1 - 1 drawn again when it is
   shown already (0 and the height: all). WITHOUT WAITING: false when the ask
   before is not done - ask again. It stays until another ask. */
bool screen_paint(screen_paint_fn paint, int y0, int y1);

/* Fills a box of the canvas; rgb is 0xRRGGBB. */
void screen_box(const screen_canvas_t *to, int x, int y, int w, int h, uint32_t rgb);

/* Writes text, each font pixel s x s; characters not in the font left out. */
void screen_text(const screen_canvas_t *to, int x, int y, int s, const char *text, uint32_t rgb);

/* A LETTER OF A DRAWN FONT (delivery 81; font_roboto.h, made by
   tools/make_font.py). */
typedef struct {
    /* Where its picture begins among the font's. */
    uint16_t at;
    /* The picture's size, in pixels. */
    uint8_t w;
    /* As said. */
    uint8_t h;
    /* Its left edge from where the letter is put, its top from the line it
       stands on (up is less). */
    int8_t left;
    /* As said. */
    int8_t top;
    /* How far the next letter is, in sixteenths of a pixel. */
    uint16_t advance;
} screen_glyph_t;

/* A font at one size: four signs of a keyboard's (SIGN_), then the characters
   32 - 126. */
typedef struct {
    /* The pictures: sixteen shades, two pixels a byte, the left one in the high
       half, each row from a byte's beginning. */
    const uint8_t *bits;
    /* The letters. */
    const screen_glyph_t *glyphs;
    /* How high a capital is, in pixels. */
    int cap;
} screen_font_t;

/* Signs, as characters of a text: shift ... */
#define SIGN_SHIFT "\001"
/* ... shift pressed ... */
#define SIGN_SHIFTED "\002"
/* ... capitals locked ... */
#define SIGN_CAPS "\003"
/* ... delete. */
#define SIGN_BACK "\004"

/* The font at 12, 16, 24 and 36 pixels. */
extern const screen_font_t *const screen_fonts[4];
/* Which is which. */
#define FONT_12 (screen_fonts[0])
/* As said. */
#define FONT_16 (screen_fonts[1])
/* As said. */
#define FONT_24 (screen_fonts[2])
/* As said. */
#define FONT_36 (screen_fonts[3])

/* How wide a text is, in pixels. */
int screen_label_width(const screen_font_t *font, const char *text);

/* Writes text from x on, standing on the line y, its edges smooth against what
   is there already. */
void screen_label(const screen_canvas_t *to, int x, int y, const screen_font_t *font, const char *text, uint32_t rgb);

/* Writes it in the middle of x, a capital's middle at y. */
void screen_label_mid(const screen_canvas_t *to, int x, int y, const screen_font_t *font, const char *text,
                      uint32_t rgb);

/* Writes it as screen_label, cut to w pixels: two stops at its end when it was
   (delivery 103; pairui.c has its own, older). 63 bytes of it at most. */
void screen_label_cut(const screen_canvas_t *to, int x, int y, int w, const screen_font_t *font, const char *text,
                      uint32_t rgb);

/* Writes text over as many lines as it takes, broken at its blanks, each w
   pixels at most (a word wider than that is cut), `lines` of them at most, the
   first standing on y, the next pitch under it. How many it wrote. */
int screen_label_words(const screen_canvas_t *to, int x, int y, int w, int pitch, const screen_font_t *font,
                       const char *text, uint32_t rgb, int lines);

/* Fills a box with round corners of r pixels. */
void screen_round(const screen_canvas_t *to, int x, int y, int w, int h, int r, uint32_t rgb);

/* Columns of the speed graph at most (delivery 20; 224 since delivery
   26 - the owner 21:28, "some columns may get overwritten due to width
   of graph": the Presto's graph is 224 pixels wide (240 less its
   margins), so 240 columns lost 16; the ResTouch's is 448, two pixels
   each). Even: pairs of columns are merged. */
#define SCREEN_GRAPH_MAX 224
/* Bytes of a graph label, its closing NUL included. */
#define SCREEN_LABEL_LEN 24

/* Sets the speed graph shown under the lines from the next screen_show
   or screen_post on (delivery 20, the owner 2026-12-16 20:42: "speed as
   time progresses With max Y = fastest transfer rate and X = time"): n
   bars (up to SCREEN_GRAPH_MAX, 0 = no graph), each 0 - 255 of the
   graph's height, oldest first, spread across the screen's width;
   top_label over its left end (the fastest rate), right_label over its
   right end (the time). kinds (NULL: all plain) colours each bar
   (delivery 25): GRAPH_PLAIN amber, GRAPH_RESENT red, GRAPH_SHUT blue,
   GRAPH_NO_MEMORY magenta. Core 0; copied when the next ask is made. */
void screen_set_graph(const uint8_t *bars, const uint8_t *kinds, int n, const char *top_label,
                      const char *right_label);

/* A graph bar's colour (delivery 25): nothing seen in its time. */
#define GRAPH_PLAIN 0
/* A resend going in its time (lwIP's timer, or fast recovery). */
#define GRAPH_RESENT 1
/* The reader's window shut in its time (it took no more). */
#define GRAPH_SHUT 2
/* lwIP short of memory in its time. */
#define GRAPH_NO_MEMORY 3

/* THE SCREEN GRABBED (delivery 22, the owner 2026-12-16 20:54: "a
   proper image of the screen rather than me messing about with
   camera"): the picture's size - the Presto's as it is held in SRAM
   (240 x 240, shown 2 x 2), the ResTouch's 480 x 320. */
void screen_grab_size(int *w, int *h);

/* Row y of the picture (0 at the top) as red, green, blue bytes, w * 3
   of them, into rgb. Core 0. The Presto's read from its picture as it is
   (a picture redrawn meanwhile can be caught half drawn); the ResTouch's
   panel cannot be read back, so its rows are drawn again from what it
   was last asked to show. Rows asked top to bottom are the cheapest. */
void screen_grab_row(int y, uint8_t *rgb);

/* True when this screen has the mode (the ResTouch has no HALF). */
bool screen_has_mode(screen_mode_t mode);

/* The screen's name and how it is driven, for the board's first lines. */
const char *screen_name(void);

/* Whole pictures drawn by core 1 since the start (DRAW and HALF). */
uint32_t screen_frames_drawn(void);

/* Pictures sent to the panel since the start: the Presto's frames fed
   (every mode but OFF), the ResTouch's whole pictures sent over SPI. */
uint32_t screen_frames_fed(void);

/* How bright the screen is when lit (delivery 87), 1 to 100 percent as the eye
   takes it; 100 until set. At once when it is lit; dark stays dark. Core 0. */
void screen_set_brightness(int percent);

/* CORE 1 WATCHED (delivery 35): core 1 counts each time round its loop,
   and keeps where it is in SRAM that a watchdog restart leaves alone -
   core 0 stops feeding the watchdog when the count stands still
   (main.c), and the next start says where core 1 was. */

/* Core 1 starting (before its loop). */
#define CORE1_AT_START 0u
/* Doing an ask of core 0's (a mode, a text, the splash). */
#define CORE1_AT_ASK 1u
/* Reading the card ahead for a stream (card.h). */
#define CORE1_AT_CARD 2u
/* Drawing (and on the ResTouch sending) a picture. */
#define CORE1_AT_DRAW 3u
/* Asleep until woken (by core 0, or the Presto's frame). */
#define CORE1_AT_WAIT 4u

/* Times core 1 has gone round its loop since the start. */
uint32_t screen_core1_beats(void);

/* Where core 1 is (CORE1_AT_*); after a watchdog restart, where it was
   (noise after a power cut). */
uint32_t screen_core1_at(void);

#endif
