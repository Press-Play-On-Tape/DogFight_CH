#!/usr/bin/env python3
"""Drew the first PNGs in art/. After that the PNGs are the art: edit them.

    python3 scripts/draw_art.py                 (only PNGs that are missing)
    python3 scripts/draw_art.py Cockpit Ground  (draws these again, over yours)
    python3 scripts/draw_art.py --force         (draws all of them again)

The lettering is made from the Arduboy game's own (original/images/Letters).
"""
import math
import random
import sys
from pathlib import Path

from PIL import Image, ImageDraw

sys.path.insert(0, str(Path(__file__).resolve().parent))
from palette import CLEAR, MAROON, PAL  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
ART = ROOT / "art"
OLD = ROOT / "original" / "images"

K, W, SK2, SK, SK1, HZ, HEDGE, GRASS, MEAD, LINEN, WOOD, GUN, STEEL, RED, GOLD = range(15)
PICTURES = {}


def picture(f):
    PICTURES[f.__name__] = f
    return f


def new(w, h, c=CLEAR):
    im = Image.new("P", (w, h), c)
    im.putpalette([v for p in PAL for v in p] + [0] * (768 - 48))
    return im


def mirror(im):
    """The left half, copied to the right."""
    w = im.width
    im.paste(im.crop((0, 0, w // 2, im.height)).transpose(Image.FLIP_LEFT_RIGHT), (w - w // 2, 0))
    return im


# --- the landscape ---------------------------------------------------------------------

@picture
def Ground():
    """128 x 128, and it repeats: every shape here wraps round the edges."""
    n = 128
    rnd = random.Random(1917)
    seeds = []
    while len(seeds) < 46:                                      # fields: the nearest seed's
        p = (rnd.randrange(n), rnd.randrange(n))
        if all(max(min(abs(p[0] - q[0]), n - abs(p[0] - q[0])), min(abs(p[1] - q[1]), n - abs(p[1] - q[1]))) > 11 for q in seeds):
            seeds.append(p)
        elif rnd.random() < .002:
            seeds.append(p)
    kinds = [(MEAD, MEAD), (GRASS, GRASS), (LINEN, LINEN), (GRASS, MEAD), (WOOD, WOOD), (LINEN, MEAD), (MEAD, MEAD), (GRASS, HEDGE)]
    field = [kinds[i % len(kinds)] + (rnd.randrange(2),) for i in range(len(seeds))]
    rnd.shuffle(field)

    def wrap(d):
        return min(abs(d), n - abs(d))

    def owner(x, y):
        x, y = x % n, y % n
        return min(range(len(seeds)), key=lambda i: wrap(x - seeds[i][0]) * 1.0 + wrap(y - seeds[i][1]) * 1.15)

    own = [[owner(x, y) for x in range(n)] for y in range(n)]
    im = new(n, n, GRASS)
    px = im.load()
    for y in range(n):
        for x in range(n):
            a, b, way = field[own[y][x]]
            px[x, y] = a if ((x if way else y) // 2) % 2 else b
            if own[y][x] != own[y][(x + 1) % n] or own[y][x] != own[(y + 1) % n][x]:
                px[x, y] = HEDGE
    # A wood or two.
    for cx, cy, r in ((22, 96, 11), (90, 30, 9), (108, 84, 7)):
        for y in range(-r, r + 1):
            for x in range(-r, r + 1):
                if x * x + y * y < r * r * rnd.uniform(.6, 1.1):
                    px[(cx + x) % n, (cy + y) % n] = HEDGE if rnd.random() < .8 else GRASS
    # A road, then a river over it with a bridge.
    for i in range(n):
        y = int(58 + 7 * math.sin(i * 2 * math.pi / n) + 3 * math.sin(i * 6 * math.pi / n)) % n
        px[i, y] = LINEN
        px[i, (y + 1) % n] = STEEL
    for i in range(n):
        x = 60 + 15 * math.sin(i * 2 * math.pi / n) + 5 * math.sin(i * 6 * math.pi / n + 1)
        for d in range(-3, 4):
            xx = int(x + d) % n
            if px[xx, i] == STEEL and abs(d) < 3:
                continue
            px[xx, i] = MEAD if abs(d) == 3 else SK if abs(d) == 2 else SK1 if d == 0 and i % 5 < 3 else SK
    # Villages by the road, from above: a lit slope, the ridge, a slope in shadow, a
    # chimney, and the shadow on the grass. Some roofs are tiled and some are slate.
    tiles, slate = (RED, GOLD, WOOD), (STEEL, HZ, GUN)
    for x, y, across, (lit, ridge, dark) in (
            (81, 45, True, tiles), (88, 43, False, slate), (95, 45, True, tiles), (102, 44, False, tiles),
            (86, 57, True, slate), (95, 57, False, tiles), (102, 56, True, tiles),
            (20, 71, True, tiles), (29, 70, False, slate)):
        for along in range(7):
            for over in range(6):
                if along == 6 or over == 5:                     # the shadow, a pixel right and down
                    c = HEDGE if along and over else None
                else:
                    c = lit if over < 2 else ridge if over == 2 else dark
                    if (along, over) == (4, 1):
                        c = W
                if c is not None:
                    px[(x + along, y + over) if across else (x + over, y + along)] = c
    return im


# --- the cockpit -------------------------------------------------------------------------

def dial(d, cx, cy, r, face=K):
    d.ellipse((cx - r - 1, cy - r - 1, cx + r + 1, cy + r + 1), fill=K)
    d.ellipse((cx - r, cy - r, cx + r, cy + r), fill=LINEN)
    d.arc((cx - r, cy - r, cx + r, cy + r), 20, 200, fill=WOOD)
    d.ellipse((cx - r + 1, cy - r + 1, cx + r - 1, cy + r - 1), fill=face)


@picture
def Cockpit():
    """128 x 46: the bottom of the screen in the cockpit view, from row 82."""
    im = new(128, 46)
    d = ImageDraw.Draw(im)
    top = 82
    # The engine cowling, humped in the middle, and the guns on it.
    d.ellipse((30, 88 - top, 97, 88 - top + 50), fill=K)
    d.ellipse((31, 89 - top, 96, 89 - top + 50), fill=GUN)
    d.ellipse((40, 90 - top, 87, 90 - top + 40), fill=STEEL)
    d.ellipse((41, 92 - top, 86, 92 - top + 40), fill=GUN)
    for gx in (49,):
        d.rectangle((gx - 1, 0, gx + 5, 20), fill=K)
        d.rectangle((gx, 1, gx + 4, 20), fill=GUN)
        d.line((gx + 1, 1, gx + 1, 20), fill=STEEL)
        for y in range(3, 14, 2):
            im.putpixel((gx + 3, y), K)
        d.rectangle((gx + 1, 0, gx + 3, 1), fill=K)
    mirror(im)
    # The dashboard.
    y0 = 97 - top
    d.rectangle((0, y0, 127, 45), fill=WOOD)
    d.line((0, y0 - 1, 127, y0 - 1), fill=K)
    d.line((0, y0, 127, y0), fill=LINEN)
    for y in range(y0 + 3, 46, 4):                             # the grain
        for x in range((y * 7) % 11, 128, 13):
            d.line((x, y, x + 4 + (x * y) % 4, y), fill=GUN if (x + y) % 3 == 0 else WOOD)
    d.line((0, 45, 127, 45), fill=K)
    # Where the score, the hearts and the guns' heat go.
    d.rectangle((2, y0 + 3, 37, y0 + 28), fill=K)
    d.rectangle((3, y0 + 4, 36, y0 + 27), outline=GUN)
    dial(d, 52, 113 - top, 11, SK)
    dial(d, 78, 113 - top, 11)
    for a in range(0, 360, 45):                                # the altimeter's marks
        im.putpixel((round(78 + 9 * math.sin(math.radians(a))), round(113 - top - 9 * math.cos(math.radians(a)))), W)
    dial(d, 111, 113 - top, 14, HEDGE)
    for sx, sy in ((41, y0 + 3), (65, y0 + 3), (41, 43), (65, 43), (91, y0 + 3), (91, 43)):
        im.putpixel((sx, sy), LINEN)
    return im


@picture
def Cockpit_Wing():
    """128 x 7: the edge of the top wing, along the top of the screen."""
    im = new(128, 7, LINEN)
    d = ImageDraw.Draw(im)
    for x in range(4, 128, 12):
        d.line((x, 0, x, 4), fill=WOOD)
    d.line((0, 4, 127, 4), fill=WOOD)
    d.line((0, 5, 127, 5), fill=GUN)
    d.line((0, 6, 127, 6), fill=K)
    d.rectangle((52, 0, 75, 3), fill=WOOD)
    return im


@picture
def Cockpit_Strut():
    """The left strut. The right one is the same, mirrored."""
    im = new(18, 92)
    d = ImageDraw.Draw(im)
    for y in range(92):
        x = 1 + y * 12 // 91
        d.line((x, y, x + 4, y), fill=K)
        d.line((x + 1, y, x + 3, y), fill=WOOD)
        im.putpixel((x + 1, y), LINEN)
    for y in (12, 13, 74, 75):
        x = 1 + y * 12 // 91
        d.line((x, y, x + 4, y), fill=GUN)
    return im


@picture
def Sight():
    im = new(23, 23)
    d = ImageDraw.Draw(im)
    d.ellipse((3, 3, 19, 19), outline=K)
    d.ellipse((4, 4, 18, 18), outline=GOLD)
    for a, b in (((11, 0), (11, 6)), ((11, 16), (11, 22)), ((0, 11), (6, 11)), ((16, 11), (22, 11))):
        d.line((a, b), fill=W)
    im.putpixel((11, 11), W)
    return im


@picture
def Sight_Hit():
    """The gunsight with an enemy in it."""
    im = Sight()
    im.putdata([RED if p == GOLD else p for p in im.getdata()])
    ImageDraw.Draw(im).rectangle((10, 10, 12, 12), fill=RED)
    return im


@picture
def Radar():
    """The radar in the chase view. The cockpit has its own on the dashboard."""
    im = new(31, 31)
    dial(ImageDraw.Draw(im), 15, 15, 14, HEDGE)
    return im


HEART = ["..KKK.KKK..",
         ".KRRRKRRRK.",
         "KRWWRRRRRRK",
         "KRWRRRRRRRK",
         "KRRRRRRRRRK",
         ".KRRRRRRRK.",
         "..KRRRRRK..",
         "...KRRRK...",
         "....KRK....",
         ".....K....."]


def pixels(rows, colours):
    im = new(len(rows[0]), len(rows))
    for y, row in enumerate(rows):
        for x, c in enumerate(row):
            if c != ".":
                im.putpixel((x, y), colours[c])
    return im


@picture
def Heart():
    return pixels(HEART, {"K": K, "R": RED, "W": W})


@picture
def Heart_Empty():
    return pixels(HEART, {"K": K, "R": GUN, "W": STEEL})


@picture
def Balloon():
    """The balloon that carries a heart: shoot it to mend your plane."""
    im = new(32, 48)
    d = ImageDraw.Draw(im)
    d.ellipse((1, 0, 30, 31), fill=K)
    d.ellipse((2, 1, 29, 30), fill=LINEN)
    d.ellipse((4, 1, 21, 25), fill=W)
    d.polygon(((9, 29), (22, 29), (18, 36), (13, 36)), fill=K)
    d.polygon(((10, 28), (21, 28), (17, 35), (14, 35)), fill=LINEN)
    d.line((13, 36, 13, 41), fill=K)
    d.line((18, 36, 18, 41), fill=K)
    d.rectangle((11, 41, 20, 47), fill=K)
    d.rectangle((12, 42, 19, 46), fill=WOOD)
    h = Heart()
    im.paste(h, (10, 10), h.point(lambda p: 255 if p != CLEAR else 0, "1"))
    return im


@picture
def Arrow():
    """Points to an enemy that is off the screen: right. The game turns it."""
    return pixels(["KK.......", "KRKK.....", "KRRRKK...", "KRRRRRKK.", "KRRRRRRRK", "KRRRRRKK.", "KRRRKK...", "KRKK.....", "KK......."],
                  {"K": K, "R": RED})


@picture
def Muzzle():
    """The flash at the end of each gun."""
    return pixels(["....G....", ".G..G..G.", "..GWWWG..", "..WWWWW..", "GGWWWWWGG", "..WWWWW..", "..GWWWG..", ".G..G..G.", "....G...."],
                  {"G": GOLD, "W": W})


# --- the planes' paint ---------------------------------------------------------------------

@picture
def Paint():
    """The planes' colours. Each row is a plane: yours, the scout, the veteran, the ace.
    Across, three each (in shadow, in half light, in full light) for the body, the wings,
    the tail and the nose, then one for the mark on the wings and one for the struts."""
    DARK = 15                                                   # maroon
    rows = [
        (GUN, STEEL, W,         GUN, STEEL, W,          DARK, RED, RED,        GUN, GUN, STEEL,    SK2, WOOD),
        (WOOD, WOOD, LINEN,     WOOD, LINEN, LINEN,     GUN, WOOD, LINEN,       K, GUN, GUN,        K, GUN),
        (K, GUN, STEEL,         K, GUN, STEEL,          GUN, STEEL, W,          WOOD, GOLD, GOLD,   W, K),
        (DARK, RED, RED,       DARK, RED, RED,        GUN, STEEL, W,          K, GUN, STEEL,      W, K),
    ]
    im = new(14, 4)
    im.putpalette([v for p in PAL[:15] + [MAROON] for v in p] + [0] * (768 - 48))    # nothing here is see-through
    im.putdata([c for r in rows for c in r])
    return im


# --- the lettering ----------------------------------------------------------------------------

def letter(ch):
    """One of the Arduboy's letters: 0 outside, 1 its outline, 2 its inside."""
    im = Image.open(OLD / "Letters" / f"Letter_{ch}.png").convert("L").point(lambda v: 1 if v > 127 else 0)
    alpha = Image.open(OLD / "Letters" / f"Letter_{ch}.png").convert("RGBA").getchannel("A")
    im = Image.composite(im, Image.new("L", im.size, 0), alpha.point(lambda v: 255 if v > 127 else 0))
    x0, y0, x1, y1 = im.getbbox()
    im = im.crop((x0, y0, x1, y1))
    big = Image.new("L", (im.width + 2, im.height + 2), 0)
    big.paste(im, (1, 1))
    ImageDraw.floodfill(big, (0, 0), 9)
    # The holes in an A, D, O and R are shut in by the outline too: they are not joined to the
    # letter's own inside, which is the biggest region.
    regions = []
    for y in range(big.height):
        for x in range(big.width):
            if big.getpixel((x, y)) == 0:
                ImageDraw.floodfill(big, (x, y), 20 + len(regions))
                regions.append(20 + len(regions))
    data = list(big.getdata())
    body = max(regions, key=data.count)
    big.putdata([1 if v == 1 else 2 if v == body else 0 for v in data])
    return big.crop((1, 1, big.width - 1, big.height - 1))


def smooth2x(im):
    """Twice the size, with its diagonals smoothed (Scale2x)."""
    w, h = im.size
    out = Image.new("L", (w * 2, h * 2))
    g = lambda x, y: im.getpixel((x, y)) if 0 <= x < w and 0 <= y < h else 0  # noqa: E731
    for y in range(h):
        for x in range(w):
            p, a, b, c, d = g(x, y), g(x, y - 1), g(x + 1, y), g(x - 1, y), g(x, y + 1)
            out.putpixel((2 * x, 2 * y), a if c == a and c != d and a != b else p)
            out.putpixel((2 * x + 1, 2 * y), b if a == b and a != c and b != d else p)
            out.putpixel((2 * x, 2 * y + 1), c if d == c and d != b and c != a else p)
            out.putpixel((2 * x + 1, 2 * y + 1), d if b == d and b != a and d != c else p)
    return out


def paint(masks, gap, ramp, scale, shadow):
    """A word in the game's colours: black round it, a white edge, a ramp inside."""
    if scale == 2:
        masks = [smooth2x(m) for m in masks]
    w = sum(m.width for m in masks) + gap * (len(masks) - 1)
    h = max(m.height for m in masks)
    word = Image.new("L", (w, h), 0)
    x = 0
    for m in masks:
        word.paste(m, (x, h - m.height))
        x += m.width + gap
    im = new(w + 2 + shadow, h + 2 + shadow)
    for dx, dy in [(i, j) for i in range(shadow + 3) for j in range(shadow + 3)
                   if abs(i - j) <= 2]:
        for yy in range(h):
            for xx in range(w):
                if word.getpixel((xx, yy)):
                    im.putpixel((min(xx + dx, im.width - 1), min(yy + dy, im.height - 1)), K)
    for yy in range(h):
        for xx in range(w):
            v = word.getpixel((xx, yy))
            if v:
                t = yy * len(ramp) / h
                c = ramp[min(int(t + (.5 if (xx + yy) % 2 and t % 1 > .6 else 0)), len(ramp) - 1)]
                im.putpixel((xx + 1, yy + 1), W if v == 1 else c)
    return im


@picture
def Title_Dog():
    return paint([letter(c) for c in "DOG"], 2, [LINEN, GOLD, GOLD, RED], 2, 1)


@picture
def Title_Fight():
    return paint([letter(c) for c in "FIGHT"], -1, [LINEN, GOLD, GOLD, RED], 2, 1)


for _c in "GAMEOVR":
    def _f(c=_c):
        return paint([letter(c)], 0, [GOLD, RED, RED], 1, 1)
    PICTURES[f"Letter_{_c}"] = _f


def main():
    args = sys.argv[1:]
    force = "--force" in args
    names = [a for a in args if a != "--force"]
    for n in names:
        if n not in PICTURES:
            sys.exit(f"no picture called {n}: {', '.join(PICTURES)}")
    ART.mkdir(exist_ok=True)
    for name, draw in PICTURES.items():
        path = ART / f"{name}.png"
        if name in names or (not names and (force or not path.exists())):
            im = draw()
            im.save(path)
            print(f"art/{name}.png  {im.width} x {im.height}")


if __name__ == "__main__":
    main()
