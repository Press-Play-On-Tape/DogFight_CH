"""Dog Fight's colours: the one place they are defined for the scripts.

Every colour is exact in RGB444, the 12-bit colour the CHGame screen shows
(each channel a multiple of 17), so a colour picked from the swatches
(art/palette/DogFight.clr) is the colour on the screen.

If you change GAME, change Palettes::Game in src/utils/Palettes.h to match,
then run:

    python3 scripts/make_art.py         (the pictures)
    python3 scripts/make_swatches.py    (the swatch files)
"""

# (name, (r, g, b)), by palette index.
GAME = [
    ("black",       (0x00, 0x00, 0x00)),    #  0  outlines, tyres, crosses
    ("white",       (0xFF, 0xFF, 0xFF)),    #  1  clouds, words
    ("deep sky",    (0x22, 0x66, 0xBB)),    #  2  the top of the sky
    ("sky",         (0x44, 0x99, 0xDD)),    #  3  the sky, rivers
    ("low sky",     (0x88, 0xCC, 0xEE)),    #  4  the sky near the horizon
    ("haze",        (0xCC, 0xDD, 0xEE)),    #  5  the horizon
    ("hedge",       (0x22, 0x55, 0x33)),    #  6  hedges, woods
    ("grass",       (0x44, 0x77, 0x44)),    #  7  fields
    ("meadow",      (0x77, 0xAA, 0x44)),    #  8  fields
    ("linen",       (0xDD, 0xCC, 0x77)),    #  9  wheat, the scouts' wings, brass
    ("wood",        (0x99, 0x66, 0x33)),    # 10  ploughed fields, struts, the dashboard
    ("gunmetal",    (0x44, 0x44, 0x55)),    # 11  metal in shadow, smoke
    ("steel",       (0xAA, 0xAA, 0xBB)),    # 12  metal in the light, the shade of clouds
    ("red",         (0xDD, 0x22, 0x33)),    # 13  the aces, hearts
    ("gold",        (0xFF, 0xAA, 0x22)),    # 14  fire, tracers, the lettering
    ("clear",       (0xFF, 0x00, 0xFF)),    # 15  see-through in the pictures. The 3D code draws
]                                           #     with it too: see MAROON

# On the screen colour 15 is a dark red, which only the 3D planes and fire use.
MAROON = (0x66, 0x11, 0x22)

# The splash screen's own colours (Press Play On Tape's splash, Regicide's),
# loaded while it shows: Palettes::Splash.
SPLASH = [
    ("black",       (0, 0, 0)),
    ("white",       (255, 255, 255)),
    ("blue",        (0, 0, 255)),
    ("light blue",  (37, 155, 255)),
    ("red",         (251, 0, 61)),
    ("orange",      (253, 146, 9)),
    ("yellow",      (255, 255, 10)),
    ("dark green",  (15, 119, 64)),
] + [("", (0, 0, 0))] * 7 + [("clear", (255, 0, 255))]

PAL = [c for _, c in GAME]
SPLASH_PAL = [c for _, c in SPLASH]

CLEAR = 15
