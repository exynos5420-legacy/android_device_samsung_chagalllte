#!/usr/bin/env python3
"""
Off-mode charger frames in the style of the GB status bar battery icon
(Cyanbread theme colors): grey outlined battery with a terminal nub, a
gradient fill inside the outline (which stays visible), a soft glow, a white
lightning bolt (the charger only shows while charging), a red battery with an
X when the state is unknown. Drawn as vectors in the icon's 22x38 grid,
4x supersampled. Writes RGB PNGs on black (what minui blits).
"""
import sys, os
from PIL import Image, ImageDraw, ImageFilter

K = 16                  # output pixels per icon unit
SS = 4                  # supersampling
OX, OY = 1.0, 6.0       # crop origin in icon units
W, H = 20, 26           # canvas in icon units

GREY = (106, 106, 106)
CYAN = ((26, 205, 217), (0, 179, 186))      # top, bottom
TEAL = ((26, 209, 184), (0, 186, 160))      # low (<= 20 %)
RED = (229, 52, 29)
WHITE = (255, 255, 255)

BODY = (3.0, 9.0, 19.0, 31.0)       # outer body (x0, y0, x1, y1)
INNER = (5.0, 11.0, 17.0, 29.0)     # inside the outline
NUB = (8.0, 7.0, 14.0, 9.4)
R_BODY, R_INNER, R_NUB = 1.4, 0.6, 0.5
BOLT = [(12.3, 12.7), (14.8, 12.7), (13.2, 18.3), (15.3, 18.3),
        (9.5, 27.6), (10.9, 20.5), (8.5, 20.5)]

S = K * SS
def px(x, y): return ((x - OX) * S, (y - OY) * S)
def box(b): return (*px(b[0], b[1]), *px(b[2], b[3]))

def mask(shape_fn):
    m = Image.new("L", (W * S, H * S), 0)
    shape_fn(ImageDraw.Draw(m))
    return m

def battery_mask(d, fill=255):
    d.rounded_rectangle(box(BODY), R_BODY * S, fill=fill)
    d.rounded_rectangle(box(NUB), R_NUB * S, fill=fill)

def gradient(colors, y0, y1):
    top, bot = colors
    g = Image.new("RGB", (W * S, H * S))
    d = ImageDraw.Draw(g)
    a, b = px(0, y0)[1], px(0, y1)[1]
    for y in range(H * S):
        t = min(1.0, max(0.0, (y - a) / max(1.0, b - a)))
        d.line([(0, y), (W * S, y)],
               fill=tuple(int(top[i] + (bot[i] - top[i]) * t) for i in range(3)))
    return g

def frame(level, bolt=True, fail=False):
    img = Image.new("RGB", (W * S, H * S), (0, 0, 0))
    color = RED if fail else None
    full = level >= 1.0
    # filled part: inside the outline, below the fill line
    if fail or level <= 0.0:
        fill_m = Image.new("L", img.size, 0)
    else:
        y_fill = INNER[3] - level * (INNER[3] - INNER[1])
        clip = mask(lambda d: d.rectangle((0, px(0, y_fill)[1], W * S, H * S), fill=255))
        shape = mask(lambda d: d.rounded_rectangle(box(INNER), R_INNER * S, fill=255))
        fill_m = Image.composite(shape, Image.new("L", img.size, 0), clip)
    colors = TEAL if (not fail and level <= 0.2) else CYAN
    # glow under everything
    glow_src = mask(battery_mask) if fail else fill_m
    glow = glow_src.filter(ImageFilter.GaussianBlur(1.1 * S))
    glow = glow.point(lambda v: int(v * 0.7))
    glow_col = Image.new("RGB", img.size, RED if fail else colors[0])
    img = Image.composite(glow_col, img, glow)
    # outline (hollow battery); no glow inside it
    outline = mask(battery_mask)
    hole = mask(lambda d: d.rounded_rectangle(box(INNER), R_INNER * S, fill=255))
    img = Image.composite(Image.new("RGB", img.size, (0, 0, 0)), img, hole)
    outline = Image.composite(Image.new("L", img.size, 0), outline, hole)
    img = Image.composite(Image.new("RGB", img.size, RED if fail else GREY), img, outline)
    # fill
    if not fail:
        img = Image.composite(gradient(colors, INNER[1], INNER[3]), img, fill_m)
    # symbol
    d = ImageDraw.Draw(img)
    if fail:
        w = 1.7 * S
        cx, cy = 11.0, 20.0
        for (x0, y0, x1, y1) in ((cx - 3.6, cy - 4.6, cx + 3.6, cy + 4.6),
                                 (cx - 3.6, cy + 4.6, cx + 3.6, cy - 4.6)):
            d.line([px(x0, y0), px(x1, y1)], fill=RED, width=int(w))
    elif bolt:
        d.polygon([px(x, y) for x, y in BOLT], fill=WHITE)
    return img.resize((W * K, H * K), Image.LANCZOS)

def main(out):
    os.makedirs(out, exist_ok=True)
    for i, lvl in enumerate((0.0, 0.2, 0.4, 0.6, 0.8, 1.0)):
        frame(lvl).save(os.path.join(out, "battery_%d.png" % i), optimize=True)
    frame(1.0).save(os.path.join(out, "battery_charge.png"), optimize=True)
    frame(0.0, fail=True).save(os.path.join(out, "battery_fail.png"), optimize=True)

if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else "images")
