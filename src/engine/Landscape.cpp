#include "Landscape.h"

#include <CHGame.h>
#include "../images/Sprites.h"
#include "../utils/Palettes.h"

// -----------------------------------------------------------------------------
//  The screen is drawn a word at a time: eight pixels. For each end of a word,
//  `rise` says how far its line of sight climbs (+) or falls (-): zero is the
//  horizon. That is all the sky needs. For the ground, the line of sight meets
//  it at the camera's height over the fall, which takes one division for every
//  eight pixels. In between, the picture is stepped through in a straight line.
// -----------------------------------------------------------------------------

namespace {

    constexpr uint8_t Word_Pixels = 8;
    constexpr uint8_t Texel_Shift = 2;                      // a pixel of Ground.png covers 4 units

    // Eight pixels of two colours, chequered: even rows, odd rows.
    constexpr uint32_t pattern(uint8_t a, uint8_t b)        { return (uint32_t)(a | b << 4) * 0x01010101u; }

    struct Band { uint32_t even, odd; };
    constexpr Band band(uint8_t a, uint8_t b)               { return { pattern(a, b), pattern(b, a) }; }

    // From the horizon up. RISE_BAND has the band for every two pixels.
    const Band SKY[] = {
        band(Colour::Haze, Colour::Haze),
        band(Colour::Haze, Colour::LowSky),
        band(Colour::LowSky, Colour::LowSky),
        band(Colour::LowSky, Colour::Sky),
        band(Colour::Sky, Colour::Sky),
        band(Colour::Sky, Colour::DeepSky),
        band(Colour::DeepSky, Colour::DeepSky),
    };

    const uint8_t RISE_BAND[64] = {
        0, 0, 0, 1, 1, 1, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3,
        3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5,
        5, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
        6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
    };

    constexpr Band Far_Ground = band(Colour::Haze, Colour::Steel);
    constexpr Band Near_Far_Ground = band(Colour::Steel, Colour::Meadow);

    struct Job {
        int32_t rise, riseX, riseY;                         // at the left of a row; the step right; the step down. Q14 pixels
        int32_t east, eastX, eastY;                         // the same for how far the line of sight goes east,
        int32_t north, northX, northY;                      // and north
        uint32_t height;                                    // Q8
        uint32_t atEast, atNorth;                           // Q20
        int32_t smaller[Images::Ground_Mips];               // use a smaller ground picture above these falls
        uint32_t sky[7][2];
        uint8_t risenBand[64];
        uint8_t rows;
    };

    // Where a line of sight meets the ground, as two 7.9 bit coordinates in one word.
    inline __attribute__((always_inline)) uint32_t groundAt(const Job &j, int32_t fall, int32_t east, int32_t north) {

        const uint32_t k = (j.height << 14) / ((uint32_t)fall >> 4);                        // Q12
        const uint32_t u = j.atEast + k * (uint32_t)(east >> 6);                            // Q20, and it wraps
        const uint32_t v = j.atNorth + k * (uint32_t)(north >> 6);
        constexpr uint8_t Shift = 20 + Texel_Shift - 9;

        return ((u >> Shift) << 16) | ((v >> Shift) & 0xFFFF);

    }

    // From SRAM, and for speed rather than size: it is most of a frame's work.
    __attribute__((optimize("O2"))) RAMFUNC(landscapeRow) void landscapeRow(const Job &j, uint32_t *out, uint8_t odd, int32_t rise, int32_t east, int32_t north) {

        const int32_t riseStep = j.riseX * Word_Pixels;
        const int32_t eastStep = j.eastX * Word_Pixels;
        const int32_t northStep = j.northX * Word_Pixels;
        const int32_t last = -j.smaller[Images::Ground_Mips - 1];

        uint32_t left = 0;
        bool haveLeft = false;

        for (uint32_t *end = out + GFX_W / Word_Pixels; out < end; out++) {

            const int32_t riseRight = rise + riseStep;

            if (rise < last && riseRight < last) {          // all ground

                if (!haveLeft) left = groundAt(j, -rise, east, north);
                const uint32_t right = groundAt(j, -riseRight, east + eastStep, north + northStep);

                const int32_t du = (int16_t)((right >> 16) - (left >> 16)) >> 3;
                const int32_t dv = (int16_t)(right - left) >> 3;
                uint32_t u = left >> 16, v = left & 0xFFFF;

                const int32_t fall = -(rise + (riseStep >> 1));
                uint32_t mip = 0;
                while (fall < j.smaller[mip] && mip < Images::Ground_Mips - 1) mip++;

                const uint8_t *picture = Images::Ground + Images::Ground_At[mip];
                const uint32_t shift = 9 + mip, stride = 6 - mip, mask = 127 >> mip;
                uint32_t pixels = 0;

                for (uint32_t n = 0; n < 32; n += 4) {
                    const uint32_t x = (u >> shift) & mask;
                    const uint8_t two = picture[(((v >> shift) & mask) << stride) + (x >> 1)];
                    pixels |= (uint32_t)((x & 1) ? two >> 4 : two & 15) << n;
                    u += du;
                    v += dv;
                }

                *out = pixels;
                left = right;
                haveLeft = true;

            }
            else {

                haveLeft = false;

                const int32_t a = rise >> 15, b = riseRight >> 15;
                const uint32_t bandA = a < 0 ? 99 : j.risenBand[a > 63 ? 63 : a];
                const uint32_t bandB = b < 0 ? 99 : j.risenBand[b > 63 ? 63 : b];

                if (bandA == bandB && bandA != 99) *out = j.sky[bandA][odd];
                else {

                    // The horizon, or two bands of the sky: pixel by pixel.

                    uint32_t pixels = 0;
                    int32_t r = rise;

                    for (uint32_t mask = 15; mask; mask <<= 4, r += j.riseX) {
                        uint32_t p;
                        if (r >= 0) p = j.sky[j.risenBand[(r >> 15) > 63 ? 63 : r >> 15]][odd];
                        else if (r > (last >> 1)) p = odd ? Far_Ground.odd : Far_Ground.even;
                        else p = odd ? Near_Far_Ground.odd : Near_Far_Ground.even;
                        pixels |= p & mask;
                    }

                    *out = pixels;

                }

            }

            rise = riseRight;
            east += eastStep;
            north += northStep;

        }

    }

}


void drawLandscape(const Camera &camera) {

    const Vec3 &r = camera.facing.right, &u = camera.facing.up, &f = camera.facing.fwd;

    // Along each axis of the world, a pixel's line of sight is
    //     right * (x - centreX) + up * (centreY - y) + forward * Focal

    static Job j;                                           // off the stack, which is small

    j.riseX = r.y;  j.riseY = -u.y;
    j.eastX = r.x;  j.eastY = -u.x;
    j.northX = r.z; j.northY = -u.z;
    j.rise  = -r.y * camera.centreX + u.y * camera.centreY + f.y * Camera::Focal;
    j.east  = -r.x * camera.centreX + u.x * camera.centreY + f.x * Camera::Focal;
    j.north = -r.z * camera.centreX + u.z * camera.centreY + f.z * Camera::Focal;

    j.height = camera.at.y < units(2) ? units(2) : camera.at.y;
    j.atEast = (uint32_t)camera.at.x << 12;
    j.atNorth = (uint32_t)camera.at.z << 12;

    // A pixel of the screen covers more of the ground the further away it is. When it
    // covers about three of the picture's pixels, a picture half the size is used.

    for (uint8_t m = 0; m < Images::Ground_Mips; m++) {
        const int32_t fall = rootOf(((j.height * Camera::Focal) / 12) >> m);                // Q4 pixels
        j.smaller[m] = fall << 10;
    }

    memcpy(j.sky, SKY, sizeof(j.sky));
    memcpy(j.risenBand, RISE_BAND, sizeof(j.risenBand));

    uint32_t *out = (uint32_t *)gfx_fb;

    for (uint8_t y = 0; y < camera.height; y++) {

        gfx_waitRow(y + 1);                                 // the last frame's row has gone to the screen
        landscapeRow(j, out, y & 1, j.rise, j.east, j.north);

        out += GFX_FB_STRIDE / 4;
        j.rise += j.riseY;
        j.east += j.eastY;
        j.north += j.northY;

    }

}
