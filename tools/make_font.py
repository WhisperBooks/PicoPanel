"""The keyboard's letters (delivery 81): a font's plain characters, 32 - 126,
drawn at four sizes into spike/speedtest_c/font_roboto.h - sixteen shades a
pixel, two pixels a byte -, and four signs of a keyboard's that are drawn here:
shift, shift pressed, capitals locked, delete.

The font: Roboto Medium, Apache 2.0 (licenses/), as in the npm package
roboto-fontface 0.10.0: package/fonts/roboto/Roboto-Medium.woff. It is not in
this repository; the header made from it is.

Run from the repository root (fonttools and Pillow wanted):
  python3 tools/make_font.py <Roboto-Medium.woff>
"""
import io
import sys

from fontTools.ttLib import TTFont
from PIL import Image, ImageDraw, ImageFont

TO = "spike/speedtest_c/font_roboto.h"
# Each size: the name in the code, the em in pixels.
SIZES = [("font_12", 12), ("font_16", 16), ("font_24", 24), ("font_36", 36)]
# The signs' codes, before the letters.
SIGNS = 4


def sign(which, em):
    """A sign, drawn eight times as large and made small: grey, em wide."""
    s = em * 8
    im = Image.new("L", (s, s), 0)
    d = ImageDraw.Draw(im)
    line = max(8, s // 11)

    def p(*xy):
        return [(x * s / 100, y * s / 100) for x, y in xy]

    arrow = p((50, 8), (92, 52), (68, 52), (68, 84), (32, 84), (32, 52), (8, 52))
    if which == 0:                       # an outline
        d.line(arrow + arrow[:2], fill=255, width=line, joint="curve")
    if which == 1:
        d.polygon(arrow, fill=255)
    if which == 2:                       # with the bar under it
        d.polygon(p((50, 4), (90, 46), (67, 46), (67, 70), (33, 70), (33, 46), (10, 46)), fill=255)
        d.rectangle([33 * s / 100, 79 * s / 100, 67 * s / 100, 90 * s / 100], fill=255)
    if which == 3:
        box = p((4, 50), (30, 20), (96, 20), (96, 80), (30, 80))
        d.line(box + box[:2], fill=255, width=line, joint="curve")
        for a in (p((47, 37), (74, 63)), p((74, 37), (47, 63))):
            d.line(a, fill=255, width=line)
    return im.resize((em, em), Image.LANCZOS)


def main(path):
    ttf = TTFont(path)
    version = ttf["name"].getDebugName(5)
    ttf.flavor = None
    raw = io.BytesIO()
    ttf.save(raw)
    out = [
        "/* font_roboto.h - Roboto Medium (%s), Copyright 2011 Google Inc.," % version.split(";")[0],
        "   Apache License 2.0 (licenses/): its characters 32 - 126 as pictures at",
        "   four sizes, and four signs of a keyboard's. MADE BY tools/make_font.py:",
        "   change that, not this. Two pixels a byte, the left one in the high half. */",
        "",
        "#ifndef FONT_ROBOTO_H",
        "#define FONT_ROBOTO_H",
        "",
        "#include \"screen.h\"",
        "",
    ]
    total = 0
    for name, em in SIZES:
        raw.seek(0)
        font = ImageFont.truetype(raw, em)
        data, glyphs = bytearray(), []
        for code in list(range(SIGNS)) + list(range(32, 127)):
            if code < SIGNS:
                pic, left, top, advance = sign(code, em), 0, -round(em * 0.86), em * 16
            else:
                ch = chr(code)
                x0, y0, x1, y1 = font.getbbox(ch, anchor="ls")
                pic = Image.new("L", (max(1, x1 - x0), max(1, y1 - y0)), 0)
                ImageDraw.Draw(pic).text((-x0, -y0), ch, fill=255, font=font, anchor="ls")
                left, top, advance = x0, y0, round(font.getlength(ch) * 16)
                if ch == " ":
                    pic = Image.new("L", (1, 1), 0)
            w, h = pic.size
            glyphs.append((len(data), w, h, left, top, advance))
            px = [min(15, (v * 15 + 127) // 255) for v in pic.tobytes()]
            for y in range(h):
                row = px[y * w:(y + 1) * w] + [0]
                data += bytes(row[i] << 4 | row[i + 1] for i in range(0, w, 2))
        cap = -font.getbbox("H", anchor="ls")[1]
        out.append("/* The pictures at %d pixels. */" % em)
        out.append("static const uint8_t %s_bits[] = {" % name)
        for i in range(0, len(data), 24):
            out.append("    " + "".join("%d," % b for b in data[i:i + 24]))
        out += ["};", "/* Where each is, and its place on the line. */",
                "static const screen_glyph_t %s_glyphs[] = {" % name]
        for i in range(0, len(glyphs), 4):
            out.append("    " + " ".join("{%d,%d,%d,%d,%d,%d}," % g for g in glyphs[i:i + 4]))
        out += ["};", "/* Roboto at %d pixels. */" % em,
                "static const screen_font_t %s = {%s_bits, %s_glyphs, %d};" % (name, name, name, cap), ""]
        total += len(data) + 10 * len(glyphs)
    out += ["#endif", ""]
    with open(TO, "w", encoding="ascii", newline="\n") as f:
        f.write("\n".join(out))
    print(TO, total, "bytes in flash")


main(sys.argv[1])
