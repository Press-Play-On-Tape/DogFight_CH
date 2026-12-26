#pragma once

#include <stdint.h>

namespace Palettes {

    // The game's colours, in RGB444: GAME in scripts/palette.py (make_art.py
    // checks that they agree). Colour 15 is see-through in the pictures, so on
    // the screen it is free for the 3D code: a dark red (MAROON).
    static const uint16_t Game[16] = {
        0x000,      //  0 black
        0xFFF,      //  1 white
        0x26B,      //  2 deep sky
        0x49D,      //  3 sky
        0x8CE,      //  4 low sky
        0xCDE,      //  5 haze
        0x253,      //  6 hedge
        0x474,      //  7 grass
        0x7A4,      //  8 meadow
        0xDC7,      //  9 linen
        0x963,      // 10 wood
        0x445,      // 11 gunmetal
        0xAAB,      // 12 steel
        0xD23,      // 13 red
        0xFA2,      // 14 gold
        0x612,      // 15 maroon
    };

    // The splash screen's own colours, Regicide's: SPLASH in scripts/palette.py.
    static const uint16_t Splash[16] = {
        0x000,      //  0 black
        0xFFF,      //  1 white
        0x00F,      //  2 blue
        0x29F,      //  3 light blue
        0xF04,      //  4 red
        0xF91,      //  5 orange
        0xFF1,      //  6 yellow
        0x174,      //  7 dark green
        0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000,
        0xF0F,      // 15 clear: never drawn
    };

    namespace SplashColour {
        constexpr uint8_t White = 1;
    }

}

// The game's colours by name (Palettes::Game).
namespace Colour {

    constexpr uint8_t Black = 0;
    constexpr uint8_t White = 1;
    constexpr uint8_t DeepSky = 2;
    constexpr uint8_t Sky = 3;
    constexpr uint8_t LowSky = 4;
    constexpr uint8_t Haze = 5;
    constexpr uint8_t Hedge = 6;
    constexpr uint8_t Grass = 7;
    constexpr uint8_t Meadow = 8;
    constexpr uint8_t Linen = 9;
    constexpr uint8_t Wood = 10;
    constexpr uint8_t Gunmetal = 11;
    constexpr uint8_t Steel = 12;
    constexpr uint8_t Red = 13;
    constexpr uint8_t Gold = 14;
    constexpr uint8_t Maroon = 15;

}
