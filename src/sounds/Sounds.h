#pragma once

// -----------------------------------------------------------------------------
//  Sound on CHGame's buzzer, which plays one note at a time. The Arduboy game
//  was silent: these are all new. An effect cuts off any other of the same
//  priority or lower, so the guns are lowest.
// -----------------------------------------------------------------------------

#include <CHGame.h>

namespace Sounds {

    AUDIO_STEPS(SELECT)     = { AUDIO_STEP(1800, 0, 14) };
    AUDIO_STEPS(GUN)        = { AUDIO_STEP(900, 260, 22), AUDIO_STEP(400, 140, 26) };
    AUDIO_STEPS(ENEMY_GUN)  = { AUDIO_STEP(520, 180, 20) };
    AUDIO_STEPS(STRIKE)     = { AUDIO_STEP(2900, 2200, 16), AUDIO_STEP(1500, 700, 26) };
    AUDIO_STEPS(JAMMED)     = { AUDIO_STEP(300, 0, 50), AUDIO_REST(30), AUDIO_STEP(240, 0, 90) };
    AUDIO_STEPS(PULL_UP)    = { AUDIO_STEP(1400, 0, 60), AUDIO_REST(40), AUDIO_STEP(1400, 0, 60) };
    AUDIO_STEPS(HURT)       = { AUDIO_STEP(700, 120, 90), AUDIO_STEP(420, 80, 120) };
    AUDIO_STEPS(BEHIND)     = { AUDIO_STEP(700, 120, 70), AUDIO_STEP(1760, 0, 70), AUDIO_STEP(1320, 0, 70), AUDIO_STEP(1760, 0, 70), AUDIO_STEP(1320, 0, 90) };
    AUDIO_STEPS(MENDED)     = { AUDIO_STEP(1046, 0, 50), AUDIO_STEP(1318, 0, 50), AUDIO_STEP(1568, 0, 50), AUDIO_STEP(2093, 0, 110) };
    AUDIO_STEPS(EXPLODE)    = { AUDIO_STEP(1200, 200, 60), AUDIO_STEP(700, 90, 90), AUDIO_STEP(420, 60, 130), AUDIO_STEP(200, 40, 160) };
    AUDIO_STEPS(FALL)       = { AUDIO_STEP(1900, 1300, 400), AUDIO_STEP(1300, 800, 400), AUDIO_STEP(800, 380, 400), AUDIO_STEP(380, 160, 400) };
    AUDIO_STEPS(CRASH)      = { AUDIO_STEP(900, 60, 140), AUDIO_STEP(500, 40, 200), AUDIO_STEP(260, 40, 260), AUDIO_STEP(120, 40, 300) };
    AUDIO_STEPS(LOOP)       = { AUDIO_STEP(300, 900, 700), AUDIO_STEP(900, 1100, 300), AUDIO_STEP(1100, 420, 700) };
    AUDIO_STEPS(LETTER)     = { AUDIO_STEP(330, 120, 40) };

    // In the order of Sound::Effect.
    static const audio::Effect EFFECTS[] = {
        AUDIO_EFFECT(SELECT, 1),
        AUDIO_EFFECT(GUN, 2),
        AUDIO_EFFECT(ENEMY_GUN, 1 | audio::SOFT),
        AUDIO_EFFECT(STRIKE, 3),
        AUDIO_EFFECT(JAMMED, 4),
        AUDIO_EFFECT(PULL_UP, 4),
        AUDIO_EFFECT(HURT, 6 | audio::GLIDE),
        AUDIO_EFFECT(BEHIND, 6 | audio::GLIDE),
        AUDIO_EFFECT(MENDED, 6),
        AUDIO_EFFECT(EXPLODE, 5 | audio::GLIDE),
        AUDIO_EFFECT(FALL, 7 | audio::GLIDE),
        AUDIO_EFFECT(CRASH, 8 | audio::GLIDE),
        AUDIO_EFFECT(LOOP, 1 | audio::SOFT | audio::GLIDE),
        AUDIO_EFFECT(LETTER, 2),
    };

    // (MIDI note, length) pairs, 0 = a rest. Marches, written for this game.

    static const uint8_t TITLE_NOTES[] = {
        67,2, 72,3, 72,1, 72,2, 76,2, 74,3, 72,1, 74,2, 67,2,
        76,3, 76,1, 76,2, 79,2, 77,3, 76,1, 74,4,
        67,2, 72,3, 72,1, 72,2, 76,2, 79,3, 77,1, 76,2, 72,2,
        74,2, 76,1, 74,1, 71,2, 67,2, 72,4, 0,2,
        81,3, 81,1, 79,2, 76,2, 77,3, 76,1, 74,4,
        79,3, 79,1, 76,2, 72,2, 74,2, 71,2, 67,4,
        72,1, 71,1, 72,1, 74,1, 76,2, 79,2, 81,2, 79,2, 76,2, 72,2,
        74,2, 76,1, 74,1, 71,2, 74,2, 72,6, 0,8,
    };

    static const uint8_t TAKE_OFF_NOTES[] = { 67,1, 67,1, 72,2, 67,1, 72,1, 76,2, 72,1, 76,1, 79,4 };
    static const uint8_t GAME_OVER_NOTES[] = { 72,3, 71,3, 69,3, 67,3, 65,2, 64,2, 62,2, 60,8 };
    static const uint8_t BEST_NOTES[] = { 72,1, 76,1, 79,1, 84,3, 79,1, 84,6 };

    static const audio::Melody TITLE = { TITLE_NOTES, sizeof(TITLE_NOTES) / 2, 105, 14 };
    static const audio::Melody TAKE_OFF = { TAKE_OFF_NOTES, sizeof(TAKE_OFF_NOTES) / 2, 80, 12 };
    static const audio::Melody GAME_OVER = { GAME_OVER_NOTES, sizeof(GAME_OVER_NOTES) / 2, 110, 14 };
    static const audio::Melody BEST = { BEST_NOTES, sizeof(BEST_NOTES) / 2, 95, 12 };

}
