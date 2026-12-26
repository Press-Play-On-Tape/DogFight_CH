// Dog Fight, for CHGame.
//
// A biplane, a pair of guns, and a sky full of people who want you out of it.
// The original is Press Play On Tape's Arduboy game (its files are kept in
// original/). This is a remake: the planes, the landscape and the sky are 3D.
//
// Every picture is in art/*.png, at the size it is drawn: edit those, then run
// python3 scripts/make_art.py to rebuild src/images/Sprites.*. How it plays is
// in src/utils/Constants.h.

// Arduino finds libraries from the sketch's own includes, so both are named here.
#include <CHGame.h>
#include <CHGfx.h>

#include "src/Game.h"
#include "src/utils/Constants.h"
#include "src/utils/Cookie.h"
#include "src/utils/Palettes.h"

static Game game;

void setup() {

    chgame.boot();
    dbg::begin("DOGFIGHT 1.0");
    gfx_begin(GFX_DIV2, GFX_12BPP);
    pal::init(Palettes::Splash);        // the splash's own colours; the game's come in after it
    pal::setCycling(false);             // 14 and 15 are the game's colours, not FX_A / FX_B
    chgame.setFrameRate(Constants::FrameRate);

    game.setup();

}

void loop() {

    dbg::poll();
    if (!chgame.nextFrame()) return;
    chgame.pollButtons();               // START held for 3 s leaves for the game menu, from here

    pal::tick();
    audio::update();
    cookie.flush();                     // a changed save is written here

    // The last frame is still going to the screen while this one is worked out and its
    // landscape drawn, down the screen behind it (drawLandscape()).

#ifdef DOGFIGHT_PERF
    const uint32_t from = micros();
#endif

    game.loop();

#ifdef DOGFIGHT_PERF
    static uint32_t worst; static uint8_t hold;
    const uint32_t took = micros() - from;
    if (took > worst || ++hold > 80) { worst = took; hold = 0; }
    char words[12]; fmtInt(words, took / 100); text35s(2, 20, words, 1); fmtInt(words, worst / 100); text35s(2, 27, words, 14);
#endif

    pal::commit();
    gfx_flushAsync();

}
