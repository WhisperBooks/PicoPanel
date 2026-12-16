"""The splash screens of the timing test (delivery 17, the owner
2026-12-16 18:51: "a startup splash screen - see the one we used for
WebOS - that's OK if re-done for this device").

The drawing is ReaderWebOS's (its tools/make_icons.py, splash()): the
navy, the title cream and amber, the strap-line, a shelf of books along
the foot with one lit amber. Here the title is "epubunum PicoPanel" and
there are two sizes:
  - the Presto's: 240 x 240 (its picture in SRAM, shown 2 x 2 on the
    480 x 480 panel - notes/spike.md 7), the title on two lines;
  - the ResTouch 3.5's: 480 x 320, landscape, the title on one line.

Each is written as a C header of run-length codes in flash: a palette
of at most 128 colours (r, g, b) and, row by row, pairs of (run 1 - 255,
palette index) - no run crosses a row's end, so a row can be drawn
alone. The board turns the palette into its own pixel format.

The text is drawn HERE with Inter (SIL Open Font Licence 1.1, which
lets pictures made with it be shipped); the board holds no font for it,
only the pixels. Where Inter is not installed the headers are left as
they are.

Run from the repository root (Pillow):
  python3 tools/make_splash.py
"""
import os
import random

from PIL import Image, ImageDraw, ImageFont

NAVY = (28, 52, 84)
CREAM = (251, 247, 239)
AMBER = (255, 190, 40)
DEEP = (16, 29, 51)
STRAP = (214, 222, 234)
FONT = '/usr/share/fonts/opentype/inter/'
STRAP_TEXT = 'You\u2019ve seen the Film, now Watch the Book'
# the spines' colours (ReaderWebOS's)
SPINES = [(122, 46, 46), (150, 64, 52), (60, 96, 74), (44, 80, 120), (198, 186, 160), (92, 62, 104),
          (176, 120, 60), (70, 70, 90), (140, 150, 120), (210, 200, 182), (110, 40, 60), (48, 110, 120)]
OUT = 'spike/speedtest_c/'


def shelf(d, f, w_px, shelf_y, hmin, hmax, wmin, wmax, margin, lit_at, seed=7):
    """A shelf of spines standing on shelf_y, one lit amber near lit_at."""
    rnd = random.Random(seed)
    d.rectangle([0, f(shelf_y), f(w_px), f(shelf_y + max(3, w_px / 90))], fill=DEEP)
    widths = [wmin + (wmax - wmin) * k / 6 for k in range(7)]
    heights = [hmin + (hmax - hmin) * k / 7 for k in range(8)]
    x = margin
    while x < w_px - margin:
        w = rnd.choice(widths)
        h = rnd.choice(heights)
        if x + w > w_px - margin:
            break
        lit = lit_at is not None and abs(x - lit_at) < w and w >= widths[2]
        col = AMBER if lit else rnd.choice(SPINES)
        top = shelf_y - h
        right = x + w - w * 0.09
        d.rounded_rectangle([f(x), f(top), f(right), f(shelf_y)], radius=f(w * 0.08), fill=col)
        band = tuple(max(0, c - 40) for c in col)
        bh = h * 0.028
        d.rectangle([f(x), f(top + h * 0.09), f(right), f(top + h * 0.09 + bh)], fill=band)
        d.rectangle([f(x), f(shelf_y - h * 0.14), f(right), f(shelf_y - h * 0.14 + bh)], fill=band)
        if lit:
            lit_at = None
        x += w + rnd.choice([0, w * 0.05, w * 0.1])


def centred(d, y, text, font, fill, w_px, f):
    """A line of text centred across the picture at y."""
    w = d.textlength(text, font=font)
    d.text(((f(w_px) - w) / 2, f(y)), text, font=font, fill=fill)


def title(d, y, w_px, f, size, stacked):
    """"epubunum" cream and "PicoPanel" amber, on two lines or one."""
    t1 = ImageFont.truetype(FONT + 'InterDisplay-Bold.otf', f(size))
    t2 = ImageFont.truetype(FONT + 'InterDisplay-SemiBold.otf', f(size))
    if stacked:
        centred(d, y, 'epubunum', t1, CREAM, w_px, f)
        centred(d, y + size * 1.08, 'PicoPanel', t2, AMBER, w_px, f)
    else:
        a, b = 'epubunum ', 'PicoPanel'
        wa = d.textlength(a, font=t1)
        wb = d.textlength(b, font=t2)
        x = (f(w_px) - wa - wb) / 2
        d.text((x, f(y)), a, font=t1, fill=CREAM)
        d.text((x + wa, f(y)), b, font=t2, fill=AMBER)


def presto(w=240, ss=4):
    """The Presto's: 240 x 240, drawn ss times larger, then scaled down."""
    f = lambda v: int(round(v * ss))
    im = Image.new('RGB', (w * ss, w * ss), NAVY)
    d = ImageDraw.Draw(im)
    title(d, 22, w, f, 42, True)
    st = ImageFont.truetype(FONT + 'InterDisplay-MediumItalic.otf', f(14))
    centred(d, 124, 'You\u2019ve seen the Film,', st, STRAP, w, f)
    centred(d, 142, 'now Watch the Book', st, STRAP, w, f)
    shelf(d, f, w, 224, 44, 62, 9, 15, 8, 118)
    return im.resize((w, w), Image.LANCZOS)


def restouch(w=480, h=320, ss=3):
    """The ResTouch's: 480 x 320, drawn ss times larger, then scaled down."""
    f = lambda v: int(round(v * ss))
    im = Image.new('RGB', (w * ss, h * ss), NAVY)
    d = ImageDraw.Draw(im)
    title(d, 46, w, f, 46, False)
    st = ImageFont.truetype(FONT + 'InterDisplay-MediumItalic.otf', f(22))
    centred(d, 118, STRAP_TEXT, st, STRAP, w, f)
    shelf(d, f, w, 292, 80, 112, 14, 24, 14, 250)
    return im.resize((w, h), Image.LANCZOS)


def header(im, name, guard, board):
    """Writes the picture as a header of run-length codes (see the top)."""
    q = im.quantize(colors=128, method=Image.MEDIANCUT, dither=Image.NONE)
    pal = q.getpalette()[:3 * 128]
    w, h = q.size
    px = q.load()
    used = max(px[x, y] for y in range(h) for x in range(w)) + 1
    codes = []
    for y in range(h):
        x = 0
        while x < w:
            c = px[x, y]
            run = 1
            while x + run < w and run < 255 and px[x + run, y] == c:
                run += 1
            codes += [run, c]
            x += run
    lines = ['/* %s - the splash screen of the timing test on the %s, %d x %d' % (name, board, w, h),
             '   (delivery 17). MADE BY tools/make_splash.py - not edited by hand.',
             '   Run-length codes: per row, pairs of (run 1 - 255, palette index); no',
             '   run crosses a row. The text in it was drawn with Inter (SIL Open',
             '   Font Licence 1.1); only the pixels are here. */',
             '',
             '#ifndef %s' % guard, '#define %s' % guard, '',
             '#include <stdint.h>', '',
             '/* The picture\'s width. */', '#define SPLASH_W %d' % w,
             '/* The picture\'s height. */', '#define SPLASH_H %d' % h,
             '/* Colours in the palette. */', '#define SPLASH_COLOURS %d' % used, '',
             '/* The palette: red, green, blue of each colour. */',
             'static const uint8_t splash_palette[SPLASH_COLOURS][3] = {']
    for i in range(used):
        lines.append('    {%d, %d, %d},' % tuple(pal[3 * i:3 * i + 3]))
    lines += ['};', '', '/* Bytes of the codes. */', '#define SPLASH_CODE_BYTES %d' % len(codes), '',
              '/* The codes, row after row from the top. */',
              'static const uint8_t splash_codes[SPLASH_CODE_BYTES] = {']
    for i in range(0, len(codes), 16):
        lines.append('    ' + ', '.join(str(v) for v in codes[i:i + 16]) + ',')
    lines += ['};', '', '#endif', '']
    with open(OUT + name, 'w', newline='\n') as fh:
        fh.write('\n'.join(lines))
    print(OUT + name, '%d x %d, %d colours, %d bytes of codes' % (w, h, used, len(codes)))


def main():
    if not os.path.exists(FONT + 'InterDisplay-Bold.otf'):
        print('Inter is not installed here: the splash headers are kept as they are')
        return
    header(presto(), 'splash_presto.h', 'SPLASH_PRESTO_H', 'Presto')
    header(restouch(), 'splash_restouch.h', 'SPLASH_RESTOUCH_H', 'ResTouch 3.5')


if __name__ == '__main__':
    main()
