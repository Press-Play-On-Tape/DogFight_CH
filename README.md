# Dog Fight for CHGame

A biplane, two machine guns, and a sky full of people who want you out of it. Bank into your turns, get on their tails, and watch your own.

This is a remake of Press Play On Tape's Arduboy game. The Arduboy project is kept, untouched, in [original/](original/). The splash screen is Regicide's.

## Controls

| Button | Flying | Title |
|---|---|---|
| LEFT / RIGHT | Bank, and so turn. Let go to level out | Change a setting |
| UP / DOWN | Dive / climb, as a stick does. The title's menu swaps them | Move |
| Climb, twice quickly | Loop the loop | |
| A | Full throttle | Choose |
| B | Fire. Hold it, but not until the guns jam | |
| SELECT | Cockpit view, or chase view | |
| START | Pause | Take off |

Hold START for four and a half seconds to go back to the CHGame menu. The settings, the view and the best score are saved.

## Playing

- **You have three hearts.** Each hit takes two fifths of one. Shoot a **balloon** to get a whole one back.
- **Two enemies** at first, and one more for every four you shoot down, up to five. They get faster, and shoot straighter, as you score. The ones far ahead of you fly slower, so you can catch them.
- **Scouts** (linen) take 5 hits. **Veterans** (grey) come after 6 kills and take 7. After every tenth kill comes an **ace** (red): 10 hits, quicker in a turn, and worth 3.
- **Loop the loop** to shake off an enemy on your tail: it flies on underneath, and you come out behind it. It takes 4 seconds and you can fire all the way round, but not steer. It needs 72 units of sky above you, so not from high up: the game says so.
- **The guns heat up:** the bar by the score. They jam when it is full, until they have cooled. Short bursts are best.
- **A plane turning hard is harder to hit.** That goes for you too.
- **The radar** shows red enemies, gold aces and the white balloon, and the red arrow points to the nearest enemy when none is in sight.

## What is new

- **Planes that turn properly.** The original had one picture of a plane coming and one of it going, in six sizes. These are 3D models. They roll into a turn, the bank is what turns them, and rolling takes time, so you can see a turn coming. Yours works the same way.
- **Enemies that fight.** They line up on you, break away before they hit you, throw hard turns one way and the other when you are on their tail, trail smoke when badly hit, and spin down burning.
- **A landscape** of fields, woods, a river and villages, a sky and clouds, all tilting with you.
- **Two views,** working dials (a horizon and an altimeter), tracers, and sound.
- **More:** a menu, a saved best score, pause, and a crash you get to watch. The ground pushes you away before you fly into it, so only the enemy can bring you down.

## Art

Every picture is a PNG in [art/](art/), at the size it is drawn. Edit them with any paint program, then rebuild the image data and the game:

```
python3 scripts/make_art.py
sh scripts/build.sh
```

`make_art.py` writes `src/images/Sprites.h` and `Sprites.cpp`, plus `art/sheet.png` (every picture, 4×) so you can check the result. Don't edit `sheet.png`: it is not read.

| Picture | What it is |
|---|---|
| `Ground` | The landscape: 128 × 128, repeated for ever, so its edges must join up. Nothing in it may be see-through |
| `Paint` | The planes' colours, a pixel each. Zoom in: see below |
| `Cockpit`, `Cockpit_Wing`, `Cockpit_Strut` | The cockpit. The right strut is the left one, mirrored |
| `Sight`, `Sight_Hit` | The gunsight, and with an enemy in it |
| `Radar` | The chase view's radar. The cockpit's is part of `Cockpit` |
| `Heart`, `Heart_Empty`, `Balloon`, `Arrow`, `Muzzle` | `Arrow` points right: the game turns it |
| `Title_Dog`, `Title_Fight`, `Letter_*` | The lettering, from the Arduboy's |
| `Splash_*` | The splash screen, in its own colours |

- **Transparency:** magenta (#FF00FF) is see-through. Fully transparent pixels work too.
- **Colours:** there are 15. Any other colour becomes the nearest of them. To pick them in an editor, use [art/palette/DogFight.clr](art/palette/) (the Mac colour picker: Colour Palettes tab, menu > Open..., or copy it to `~/Library/Colors`), or `DogFight.ase` or `.gpl` for other paint programs. `DogFight_Splash.*` hold the splash's colours.
- **Changing the colours themselves:** they are in two places that must agree, `GAME` in [scripts/palette.py](scripts/palette.py) and `Palettes::Game` in [src/utils/Palettes.h](src/utils/Palettes.h). `make_art.py` stops if they don't. Then run `python3 scripts/make_swatches.py`.
- **`Paint.png`** is 14 × 4. The rows are your plane, the scout, the veteran and the ace. Across are three pixels each (in shadow, half light, full light) for the body, the wings, the tail and the nose, then one for the mark on the wings and one for the struts. Here only, a dark red (#661122) can be used as well, and nothing is see-through.

Four things are not pictures, because they are worked out in 3D as you fly: the planes' shape (`CORNERS` in [src/engine/PlaneModel.cpp](src/engine/PlaneModel.cpp)), the clouds ([src/entities/Clouds.cpp](src/entities/Clouds.cpp)), smoke, fire and tracers ([src/entities/Particles.cpp](src/entities/Particles.cpp)), and the sky's bands of colour ([src/engine/Landscape.cpp](src/engine/Landscape.cpp)). The small words are the CHGame library's own letters.

`scripts/draw_art.py` drew the first PNGs. It never overwrites one already in `art/` unless you name it or pass `--force`, so your edits are safe.

## Making it easier or harder

It is all in [src/utils/Constants.h](src/utils/Constants.h), in units, degrees and seconds: how fast everything flies and turns, how many enemies and how tough, how much slower the distant ones are (`Enemy_Far_Slower`), the guns, the balloons, and where everything is on the screen. The chance of an enemy's burst hitting is in `Enemy::update()` in [src/entities/Enemy.cpp](src/entities/Enemy.cpp).

## How it is drawn

There are 40 frames a second. The ground is drawn eight pixels at a time, with one division for each eight, from SRAM, and follows the last frame down the screen as it is sent. The distance uses smaller copies of `Ground.png`, which `make_art.py` makes, so that it doesn't shimmer. The slowest frame seen with five planes close in was 22 ms of the 25 there are, coming down out of a loop, in the CHGame emulator.

To see the times on the screen (this frame and the slowest lately, in tenths of a millisecond), put `#define DOGFIGHT_PERF` at the top of `DogFight_CH.ino`.

## Sound

CHGame's buzzer plays one note at a time. The Arduboy game was silent, so the effects and the tunes are all new. They are in [src/sounds/Sounds.h](src/sounds/Sounds.h).

## Building

Open `DogFight_CH.ino` in the Arduino IDE with the CHGame board package, then choose board Rev0 or Rev1. Or, without the IDE:

```
sh scripts/build.sh            # both boards; or rev0 / rev1
python3 scripts/make_chgame.py # packs both into build/DogFight_CH.chgame, for the SD card menu
```

The game uses about 49.3 KB of the 50.9 KB of flash and 16.3 KB of the 18.4 KB of RAM, so there is not much room for more. Past 50,432 bytes of flash, CHGame keeps saves in one page instead of two, so a power cut while saving could lose the best score.

The menu picture, `docs/cart.png`, is the title screen, made by `python3 scripts/make_cart.py` after a host test run.

## Testing on a computer

```
sh scripts/host_test/run.sh
```

This flies the game on a Mac, with the CHGame library's own simulator build. It tries every button and screen, then an autopilot plays 48 whole games. It stops on undefined behaviour, a failed check, or anything drawn past the end of the framebuffer. It saves frames to `scripts/host_test/shots/`.
