#!/usr/bin/env python3
"""Builds src/images/Sprites.h and Sprites.cpp, Dog Fight's art on CHGame.

    python3 scripts/make_art.py            (from anywhere)

Every picture is a PNG in art/, named as the game names it (art/Sight.png is
Images::Sight), drawn at the size it appears on the screen. Edit them freely
and run this again.

- Colours: a PNG may be indexed in the game's palette (PAL in
  scripts/palette.py; index 15 = clear) or RGB(A). RGB(A) colours go to the
  nearest palette colour (after undoing the colour profile some Mac editors
  save with, which shifts them), and see-through pixels, or magenta
  (255, 0, 255), to clear.
- The splash (art/Splash_*.png) is in the splash's own palette (SPLASH_PAL).
- art/Ground.png is the landscape, 128 x 128, repeated for ever. Nothing in it
  may be see-through. It is also stored at 1/2, 1/4, 1/8 and 1/16 size, for the
  distance: those are made here.
- art/Paint.png is the planes' colours: see PAINT_COLUMNS.

art/sheet.png is a preview of every picture, 4x. It is not read.

Each picture is in CHGame's span4 format (gfx_sprite4: w, h, then each row's
runs, colour 15 = clear).
"""

import sys
from pathlib import Path

from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parent))
from palette import CLEAR, MAROON, PAL, SPLASH_PAL  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
ART = ROOT / "art"
OUT = ROOT / "src" / "images"
SHEET = "sheet.png"

GROUND = "Ground"
GROUND_SIZE = 128
GROUND_MIPS = 5
HAZE = 5                        # the far ground fades towards this colour ...
HAZE_BY_MIP = [0, 0, .08, .2, .34]
LAND = [3, 6, 7, 8, 9, 10]    # ... using only these

PAINT = "Paint"
PAINT_COLUMNS = 14              # body, wings, tail, nose: 3 each (shadow, half light, full light); the mark; the struts
PAINT_ROWS = 4                  # yours, the scout, the veteran, the ace


def palette_of(name):
    if name == PAINT:
        return PAL[:15] + [MAROON]
    return SPLASH_PAL if name.startswith("Splash_") else PAL


def to_srgb(im):
    """RGBA, in sRGB: some editors save a PNG in a colour profile of their own
    (Preview's "Generic RGB"), which shifts every colour a little."""
    icc = im.info.get("icc_profile")
    rgba = im.convert("RGBA")
    if not icc:
        return rgba
    import io
    from PIL import ImageCms
    try:
        src = ImageCms.ImageCmsProfile(io.BytesIO(icc))
        rgb = ImageCms.profileToProfile(rgba.convert("RGB"), src, ImageCms.createProfile("sRGB"), outputMode="RGB")
    except Exception:
        return rgba
    rgb.putalpha(rgba.getchannel("A"))
    return rgb


def nearest(p, pal, among=range(16)):
    return min(among, key=lambda i: sum((a - b) ** 2 for a, b in zip(p[:3], pal[i])))


def load_png(path, pal):
    im = Image.open(path)
    if im.mode == "P" and "transparency" not in im.info:
        p = im.getpalette() or []
        if len(p) >= 45 and [tuple(p[i * 3:i * 3 + 3]) for i in range(15)] == pal[:15]:
            return [[im.getpixel((x, y)) & 15 for x in range(im.width)] for y in range(im.height)]
    im = to_srgb(im)
    cache = {}

    def colour(p):
        if p not in cache:
            # The nearest of all 16, so a near-magenta (an editor's colour management
            # can turn #FF00FF into #FB00FF) is still clear.
            cache[p] = CLEAR if p[3] < 128 else nearest(p, pal)
        return cache[p]
    return [[colour(im.getpixel((x, y))) for x in range(im.width)] for y in range(im.height)]


def span4(pixels):
    """w, h, then per row: the number of runs, then each run as (length - 1) << 4 | colour."""
    h = len(pixels)
    w = len(pixels[0]) if h else 0
    out = [w, h]
    for row in pixels:
        row = list(row)
        while row and row[-1] == CLEAR:
            row.pop()
        runs = []
        i = 0
        while i < len(row):
            c = row[i]
            n = 1
            while i + n < len(row) and row[i + n] == c and n < 16:
                n += 1
            runs.append(((n - 1) << 4) | c)
            i += n
        out.append(len(runs))
        out += runs
    return out


def c_bytes(data, per_line=24):
    return "\n".join("    " + ", ".join(f"0x{b:02x}" for b in data[i:i + per_line]) + ","
                     for i in range(0, len(data), per_line))


def ground_mips(px):
    """The landscape at each size, as palette indices. The small ones are the average of
    the big one, a little hazier each time, dithered."""
    if len(px) != GROUND_SIZE or len(px[0]) != GROUND_SIZE or any(CLEAR in row for row in px):
        sys.exit(f"art/{GROUND}.png must be {GROUND_SIZE} x {GROUND_SIZE}, with nothing see-through")
    mips = [px]
    rgb = [[tuple(float(v) for v in PAL[c]) for c in row] for row in px]
    for m in range(1, GROUND_MIPS):
        n = len(rgb) // 2
        rgb = [[tuple(sum(rgb[2 * y + j][2 * x + i][k] for i in (0, 1) for j in (0, 1)) / 4 for k in range(3))
                for x in range(n)] for y in range(n)]
        h = HAZE_BY_MIP[m]
        want = [[[v * (1 - h) + PAL[HAZE][k] * h for k, v in enumerate(p)] for p in row] for row in rgb]
        out = [[0] * n for _ in range(n)]
        for y in range(n):                      # Floyd-Steinberg, at a quarter strength: less speckle
            for x in range(n):
                c = nearest(want[y][x], PAL, LAND)
                out[y][x] = c
                err = [(want[y][x][k] - PAL[c][k]) * .25 for k in range(3)]
                for dx, dy, w in ((1, 0, 7), (-1, 1, 3), (0, 1, 5), (1, 1, 1)):
                    if y + dy < n:
                        q = want[y + dy][(x + dx) % n]
                        for k in range(3):
                            q[k] += err[k] * w / 16
        mips.append(out)
    return mips


def check_palettes():
    """PAL and SPLASH_PAL must be the game's own colours, Palettes:: in src/utils/Palettes.h."""
    import re
    src = (ROOT / "src" / "utils" / "Palettes.h").read_text()
    for name, pal in (("Game", PAL[:15] + [MAROON]), ("Splash", SPLASH_PAL)):
        body = re.search(r"\b" + name + r"\[16\]\s*=\s*\{(.*?)\};", src, re.S).group(1)
        body = re.sub(r"//[^\n]*", "", body)
        game = [int(v, 16) for v in re.findall(r"0x([0-9A-Fa-f]{3})\b", body)]
        want = [((r * 15 + 127) // 255) << 8 | ((g * 15 + 127) // 255) << 4 | ((b * 15 + 127) // 255) for r, g, b in pal]
        if game != want:
            sys.exit(f"Palettes::{name} in src/utils/Palettes.h is not scripts/palette.py's colours: change them together\n"
                     f"  Palettes.h: {' '.join(f'{v:03X}' for v in game)}\n  palette.py: {' '.join(f'{v:03X}' for v in want)}")


def main():
    check_palettes()
    pngs = sorted(p for p in ART.glob("*.png") if p.name != SHEET)
    skipped = [p.name for p in pngs if not p.stem.isidentifier()]
    if skipped:
        print("skipped (not a C name): " + ", ".join(skipped))
    pngs = [p for p in pngs if p.stem.isidentifier()]
    names = [p.stem for p in pngs]
    for need in (GROUND, PAINT):
        if need not in names:
            sys.exit(f"art/{need}.png is missing")

    h = ["// Generated by scripts/make_art.py from art/*.png: do not edit.", "", "#pragma once", "",
         "#include <stdint.h>", "", "namespace Images {", ""]
    cpp = ["// Generated by scripts/make_art.py from art/*.png: do not edit.", "", '#include "Sprites.h"', "",
           "namespace Images {", ""]
    total = 0
    shown = []
    for p in pngs:
        name, pal = p.stem, palette_of(p.stem)
        px = load_png(p, pal)
        if name == GROUND:
            mips = ground_mips(px)
            shown += [(m, PAL) for m in mips]
            data = [row[x] | row[x + 1] << 4 for m in mips for row in m for x in range(0, len(row), 2)]
            at, offsets = 0, []
            for m in mips:
                offsets.append(at)
                at += len(m) * len(m) // 2
            h.append(f"    constexpr uint8_t Ground_Mips = {GROUND_MIPS};       // {GROUND_SIZE} x {GROUND_SIZE}, then half that, ...")
            h.append(f"    constexpr uint16_t Ground_At[Ground_Mips] = {{ {', '.join(map(str, offsets))} }};")
            h.append(f"    extern const uint8_t Ground[{len(data)}];          // rows of pixels, two to a byte, the left one low")
            cpp.append(f"const uint8_t Ground[{len(data)}] = {{\n{c_bytes(data)}\n}};\n")
        elif name == PAINT:
            if len(px) != PAINT_ROWS or len(px[0]) != PAINT_COLUMNS:
                sys.exit(f"art/{PAINT}.png must stay {PAINT_COLUMNS} x {PAINT_ROWS}")
            shown.append((px, pal))
            data = [c for row in px for c in row]
            h.append(f"    extern const uint8_t Paint[{PAINT_ROWS}][{PAINT_COLUMNS}];")
            cpp.append(f"const uint8_t Paint[{PAINT_ROWS}][{PAINT_COLUMNS}] = {{\n"
                       + "\n".join("    { " + ", ".join(map(str, r)) + " }," for r in px) + "\n};\n")
        else:
            shown.append((px, pal))
            data = span4(px)
            h.append(f"    extern const uint8_t {name}[];")
            h.append(f"    constexpr uint8_t {name}_Width = {len(px[0])}, {name}_Height = {len(px)};")
            cpp.append(f"const uint8_t {name}[] = {{\n{c_bytes(data)}\n}};\n")
        total += len(data)
    h += ["", "}", ""]
    cpp += ["}", ""]

    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / "Sprites.h").write_text("\n".join(h))
    (OUT / "Sprites.cpp").write_text("\n".join(cpp))

    # A sheet of every picture, 4x, on navy, to look at.
    x = y = rowh = 0
    W = 300
    place = []
    for px, pal in shown:
        w, hh = len(px[0]), len(px)
        if x + w > W:
            x, y, rowh = 0, y + rowh + 3, 0
        place.append((px, pal, x, y))
        x += w + 3
        rowh = max(rowh, hh)
    sheet = Image.new("RGB", (W, y + rowh), (40, 40, 90))
    for px, pal, ox, oy in place:
        for yy, row in enumerate(px):
            for xx, c in enumerate(row):
                if c != CLEAR or pal[15] == MAROON:
                    sheet.putpixel((ox + xx, oy + yy), pal[c])
    sheet.resize((sheet.width * 4, sheet.height * 4), Image.NEAREST).save(ART / SHEET)
    print(f"{len(pngs)} pictures, {total} bytes. Preview: {(ART / SHEET).relative_to(ROOT)}")


if __name__ == "__main__":
    main()
