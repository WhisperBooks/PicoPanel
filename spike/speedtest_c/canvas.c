/* canvas.c - boxes and text on either screen (screen.h; deliveries 80, 81).
   NOT product code. */

#include <stddef.h>
#include <stdint.h>

#include "screen.h"
#include "font8x8.h"
#include "font_roboto.h"

/* 0xRRGGBB as both panels take it: RGB565, the high byte first. */
static uint16_t pixel_of(uint32_t rgb) {
    uint32_t v = (rgb >> 8 & 0xF800u) | (rgb >> 5 & 0x07E0u) | (rgb >> 3 & 0x001Fu);
    return (uint16_t)(v >> 8 | v << 8);
}

/* Fills a box (screen.h). */
void screen_box(const screen_canvas_t *to, int x, int y, int w, int h, uint32_t rgb) {
    int x1 = x + w < to->w ? x + w : to->w, y1 = y + h < to->y1 ? y + h : to->y1;
    if (x < 0)
        x = 0;
    if (y < to->y0)
        y = to->y0;
    uint16_t p = pixel_of(rgb);
    for (; y < y1; y++) {
        uint16_t *row = to->pixels + (size_t)(y - to->y0) * (size_t)to->w;
        for (int i = x; i < x1; i++)
            row[i] = p;
    }
}

/* Writes text (screen.h). */
void screen_text(const screen_canvas_t *to, int x, int y, int s, const char *text, uint32_t rgb) {
    if (y >= to->y1 || y + 8 * s <= to->y0)
        return;
    for (; *text; text++, x += 8 * s) {
        unsigned char c = (unsigned char)*text;
        if (c < FONT8X8_FIRST || c > FONT8X8_LAST)
            continue;
        for (int r = 0; r < 8; r++) {
            uint8_t bits = font8x8[c - FONT8X8_FIRST][r];
            for (int col = 0; bits; col++, bits >>= 1)
                if (bits & 1u)
                    screen_box(to, x + col * s, y + r * s, s, s, rgb);
        }
    }
}

/* ---- smooth ones ------------------------------------------------------------ */

/* The font's sizes (screen.h). */
const screen_font_t *const screen_fonts[4] = {&font_12, &font_16, &font_24, &font_36};

/* Lays a colour over a pixel, so many sixteenths of it (0 - 16). */
static void lay(uint16_t *p, uint32_t rgb, uint32_t part) {
    if (part == 0)
        return;
    uint32_t was = (uint32_t)(*p >> 8 | *p << 8) & 0xFFFFu, not = 16u - part;
    uint32_t r = (rgb >> 19 & 31u) * part + (was >> 11) * not;
    uint32_t g = (rgb >> 10 & 63u) * part + (was >> 5 & 63u) * not;
    uint32_t b = (rgb >> 3 & 31u) * part + (was & 31u) * not;
    uint32_t v = (r + 8u) >> 4 << 11 | (g + 8u) >> 4 << 5 | (b + 8u) >> 4;
    *p = (uint16_t)(v >> 8 | v << 8);
}

/* A character's letter in a font, NULL when it has none. */
static const screen_glyph_t *glyph_of(const screen_font_t *font, char c) {
    unsigned char u = (unsigned char)c;
    if (u >= 1 && u <= 4)
        return &font->glyphs[u - 1];
    return u >= 32 && u <= 126 ? &font->glyphs[u - 32 + 4] : NULL;
}

/* A text's width (screen.h). */
int screen_label_width(const screen_font_t *font, const char *text) {
    int sum = 0;
    for (; *text; text++) {
        const screen_glyph_t *g = glyph_of(font, *text);
        sum += g ? g->advance : 0;
    }
    return (sum + 8) / 16;
}

/* Writes it (screen.h). */
void screen_label(const screen_canvas_t *to, int x, int y, const screen_font_t *font, const char *text, uint32_t rgb) {
    int at = x * 16 + 8;
    for (; *text; text++) {
        const screen_glyph_t *g = glyph_of(font, *text);
        if (!g)
            continue;
        const uint8_t *bits = font->bits + g->at;
        int left = (at >> 4) + g->left, top = y + g->top, bytes = (g->w + 1) / 2;
        at += g->advance;
        for (int r = 0; r < g->h; r++) {
            int py = top + r;
            if (py < to->y0 || py >= to->y1)
                continue;
            uint16_t *row = to->pixels + (size_t)(py - to->y0) * (size_t)to->w;
            for (int c = 0; c < g->w; c++) {
                int px = left + c;
                uint32_t v = bits[r * bytes + c / 2];
                v = c & 1 ? v & 15u : v >> 4;
                if (px >= 0 && px < to->w)
                    lay(&row[px], rgb, v + (v > 7u));   /* 0 - 15 to 0 - 16 */
            }
        }
    }
}

/* In the middle (screen.h). */
void screen_label_mid(const screen_canvas_t *to, int x, int y, const screen_font_t *font, const char *text,
                      uint32_t rgb) {
    screen_label(to, x - screen_label_width(font, text) / 2, y + (font->cap + 1) / 2, font, text, rgb);
}

/* A box with round corners (screen.h): each corner's pixels by how much of them
   is inside, looked at in sixteen places. */
void screen_round(const screen_canvas_t *to, int x, int y, int w, int h, int r, uint32_t rgb) {
    screen_box(to, x + r, y, w - 2 * r, h, rgb);
    screen_box(to, x, y + r, r, h - 2 * r, rgb);
    screen_box(to, x + w - r, y + r, r, h - 2 * r, rgb);
    for (int cy = 0; cy < r; cy++) {
        for (int cx = 0; cx < r; cx++) {
            uint32_t in = 0;
            for (int k = 0; k < 16; k++) {
                int dx = 8 * (r - cx) - 2 * (k & 3) - 1, dy = 8 * (r - cy) - 2 * (k >> 2) - 1;
                in += dx * dx + dy * dy <= 64 * r * r;
            }
            const int px[2] = {x + cx, x + w - 1 - cx}, py[2] = {y + cy, y + h - 1 - cy};
            for (int k = 0; k < 4; k++) {
                int qx = px[k & 1], qy = py[k >> 1];
                if (qx >= 0 && qx < to->w && qy >= to->y0 && qy < to->y1)
                    lay(to->pixels + (size_t)(qy - to->y0) * (size_t)to->w + qx, rgb, in);
            }
        }
    }
}
