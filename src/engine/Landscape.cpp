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

    // From the horizon up. RISE_BAND has the band for every two pixels. Then the two
    // bands of haze below the horizon, before the picture of the ground starts: the
    // further, and the nearer.
    const Band SKY[] = {
        band(Colour::Haze, Colour::Haze),
        band(Colour::Haze, Colour::LowSky),
        band(Colour::LowSky, Colour::LowSky),
        band(Colour::LowSky, Colour::Sky),
        band(Colour::Sky, Colour::Sky),
        band(Colour::Sky, Colour::DeepSky),
        band(Colour::DeepSky, Colour::DeepSky),
        band(Colour::Haze, Colour::Steel),
        band(Colour::Steel, Colour::Meadow),
    };

    constexpr uint8_t Bands = sizeof(SKY) / sizeof(SKY[0]);
    constexpr uint8_t Band_Far_Ground = Bands - 2, Band_Near_Far_Ground = Bands - 1;

    const uint8_t RISE_BAND[64] = {
        0, 0, 0, 1, 1, 1, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3,
        3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5,
        5, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
        6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
    };

    struct Job {
        int32_t rise, riseX, riseY;                         // at the left of a row; the step right; the step down. Q14 pixels
        int32_t east, eastX, eastY;                         // the same for how far the line of sight goes east,
        int32_t north, northX, northY;                      // and north
        uint32_t height;                                    // Q8
        uint32_t atEast, atNorth;                           // Q20
        int32_t smaller[Images::Ground_Mips];               // use a smaller ground picture above these falls
        uint32_t sky[Bands][2];
        uint8_t risenBand[64];
        uint8_t rows;
    };

    // Where a line of sight meets the ground: east and north, Q20, and they wrap every
    // 4096 units, which is eight of the picture.
    //
    // They are kept whole, and not cut down to the picture's 128 pixels, for the step
    // from one end of a word to the other. Near the horizon in a bank the two ends are
    // far apart on the ground, more than half the picture, and a step worked out from
    // cut-down coordinates went the short way round instead: the ground there came out
    // as blocks eight pixels wide, in steps along the horizon.
    struct Ground { uint32_t u, v; };

    inline __attribute__((always_inline)) Ground groundAt(const Job &j, int32_t fall, int32_t east, int32_t north) {

        const uint32_t k = (j.height << 14) / ((uint32_t)fall >> 4);                        // Q12
        return { j.atEast + k * (uint32_t)(east >> 6), j.atNorth + k * (uint32_t)(north >> 6) };

    }

    constexpr uint8_t Ground_Shift = 20 + Texel_Shift;      // from Q20 units to pixels of Ground.png

    // One pixel of a ground picture: `shift` is Ground_Shift and its mip.
    inline __attribute__((always_inline)) uint32_t groundPixel(const uint8_t *picture, uint32_t u, uint32_t v, uint32_t shift, uint32_t stride, uint32_t mask) {

        const uint32_t x = (u >> shift) & mask;
        const uint8_t two = picture[(((v >> shift) & mask) << stride) + (x >> 1)];
        return (x & 1) ? two >> 4 : two & 15;

    }

    // Which band of SKY a line of sight is in, from its rise. Below `half` is the nearer haze.
    inline __attribute__((always_inline)) uint32_t bandOf(const Job &j, int32_t rise, int32_t half) {

        if (rise >= 0) return j.risenBand[(rise >> 15) > 63 ? 63 : rise >> 15];
        return rise > half ? Band_Far_Ground : Band_Near_Far_Ground;

    }

    // The smallest ground picture: what is used next to the haze.
    constexpr uint8_t Far_Mip = Images::Ground_Mips - 1;
    constexpr uint32_t Far_Shift = Ground_Shift + Far_Mip, Far_Stride = 6 - Far_Mip, Far_Mask = 127 >> Far_Mip;

    // A row. Part of landscapeRows(), which runs from SRAM.
    //
    // The picture of the ground stops at a fall of `last`, and haze goes on from there to
    // the horizon. A word is drawn from the picture only if both its ends are on the
    // ground's side of that, so a word the edge is in used to be all haze. Flying level
    // the edge runs along a row and that is right. In a bank it slopes, and it was left
    // in steps eight pixels wide. Now the pixels of that word on the ground's side are
    // drawn from the picture too, by carrying on the straight line of the word of ground
    // beside it: no more divisions, and only the one word of a row.
    inline __attribute__((always_inline)) void landscapeRow(const Job &j, uint32_t *out, uint8_t odd, int32_t rise, int32_t east, int32_t north) {

        const int32_t riseStep = j.riseX * Word_Pixels;
        const int32_t eastStep = j.eastX * Word_Pixels;
        const int32_t northStep = j.northX * Word_Pixels;
        const int32_t last = -j.smaller[Far_Mip];
        const int32_t half = last >> 1;
        const uint8_t *const farPicture = Images::Ground + Images::Ground_At[Far_Mip];

        // A row that is all one band of the sky or the haze, as most rows above the ground
        // are flying level: its first and last pixels are in the same one.

        const int32_t riseEnd = rise + (GFX_W - 1) * j.riseX;

        if (rise >= last && riseEnd >= last) {

            const uint32_t band = bandOf(j, rise, half);

            if (band == bandOf(j, riseEnd, half)) {
                const uint32_t pixels = j.sky[band][odd];
                for (uint32_t *const end = out + GFX_W / Word_Pixels; out < end; out++) *out = pixels;
                return;
            }

        }

        Ground left = { 0, 0 };
        int32_t du = 0, dv = 0;                             // a pixel's step along the last word of ground
        bool haveLeft = false;

        for (uint32_t *const first = out, *const end = out + GFX_W / Word_Pixels; out < end; out++) {

            const int32_t riseRight = rise + riseStep;

            if (rise < last && riseRight < last) {          // all ground

                const bool fresh = !haveLeft;
                if (fresh) left = groundAt(j, -rise, east, north);
                const Ground right = groundAt(j, -riseRight, east + eastStep, north + northStep);

                du = (int32_t)(right.u - left.u) >> 3;
                dv = (int32_t)(right.v - left.v) >> 3;
                uint32_t u = left.u, v = left.v;

                // The word before has the edge in it: back along it, as far as the edge.

                if (fresh && out != first) {

                    uint32_t before = out[-1];
                    uint32_t bu = u, bv = v;
                    int32_t r = rise;

                    for (uint32_t n = 28; (r -= j.riseX) < last; n -= 4) {
                        bu -= du;
                        bv -= dv;
                        before = (before & ~(15u << n)) | groundPixel(farPicture, bu, bv, Far_Shift, Far_Stride, Far_Mask) << n;
                    }

                    out[-1] = before;

                }

                const int32_t fall = -(rise + (riseStep >> 1));
                uint32_t mip = 0;
                while (fall < j.smaller[mip] && mip < Images::Ground_Mips - 1) mip++;

                const uint8_t *picture = Images::Ground + Images::Ground_At[mip];
                const uint32_t shift = Ground_Shift + mip, stride = 6 - mip, mask = 127 >> mip;
                uint32_t pixels = 0;

                for (uint32_t n = 0; n < 32; n += 4) {
                    pixels |= groundPixel(picture, u, v, shift, stride, mask) << n;
                    u += du;
                    v += dv;
                }

                *out = pixels;
                left = right;
                haveLeft = true;

            }
            else {

                // Sky or haze. It is in bands, each a span of rise, and the rise changes
                // evenly along the word. So if its first and last pixels are in the same
                // band, all of it is.

                const int32_t riseX = j.riseX;
                const uint32_t bandA = bandOf(j, rise, half), bandB = bandOf(j, riseRight - riseX, half);
                uint32_t pixels = j.sky[bandA][odd];

                if (bandA != bandB) {

                    // Two bands, nearly always: halve the word until the pixel where the
                    // second starts is found, and take that many pixels of each.

                    uint32_t lo = 0, hi = Word_Pixels - 1;

                    while (hi - lo > 1) {
                        const uint32_t mid = (lo + hi) >> 1;
                        const uint32_t band = bandOf(j, rise + (int32_t)mid * riseX, half);
                        if (band == bandA) lo = mid;
                        else if (band == bandB) hi = mid;
                        else { hi = 0; break; }
                    }

                    if (hi) {
                        const uint32_t first = (1u << (hi * 4)) - 1;
                        pixels = (pixels & first) | (j.sky[bandB][odd] & ~first);
                    }
                    else {

                        // Three or more, as low down, where the haze is narrow: pixel by pixel.

                        pixels = 0;
                        int32_t r = rise;

                        for (uint32_t mask = 15; mask; mask <<= 4, r += riseX) pixels |= j.sky[bandOf(j, r, half)][odd] & mask;

                    }

                }

                // The edge is in this word, with the ground on its left: on along the
                // word of ground before it, as far as the edge.

                if (rise < last) {

                    if (!haveLeft) {                        // the row's first word: there is none, so from where one would be

                        left = groundAt(j, -rise, east, north);
                        const Ground before = groundAt(j, -(rise - riseStep), east - eastStep, north - northStep);
                        du = (int32_t)(left.u - before.u) >> 3;
                        dv = (int32_t)(left.v - before.v) >> 3;

                    }

                    uint32_t u = left.u, v = left.v;
                    int32_t r = rise;

                    for (uint32_t n = 0; r < last; n += 4, r += riseX) {
                        pixels = (pixels & ~(15u << n)) | groundPixel(farPicture, u, v, Far_Shift, Far_Stride, Far_Mask) << n;
                        u += du;
                        v += dv;
                    }

                }

                *out = pixels;
                haveLeft = false;

            }

            rise = riseRight;
            east += eastStep;
            north += northStep;

        }

    }

    // Every row, from SRAM and for speed rather than size: it is most of a frame's work.
    __attribute__((optimize("O2"))) RAMFUNC(landscapeRows) void landscapeRows(Job &j, uint32_t *out) {

        for (uint8_t y = 0; y < j.rows; y++) {

            gfx_waitRow(y + 1);                             // the last frame's row has gone to the screen
            landscapeRow(j, out, y & 1, j.rise, j.east, j.north);

            out += GFX_FB_STRIDE / 4;
            j.rise += j.riseY;
            j.east += j.eastY;
            j.north += j.northY;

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

    j.rows = camera.height;
    landscapeRows(j, (uint32_t *)gfx_fb);

}
