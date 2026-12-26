#include "Clouds.h"

#include <CHGame.h>
#include "../utils/Palettes.h"

namespace {

    constexpr uint8_t World_Bits = 18;                      // they repeat every 1024 units (Q8)

    struct Cloud { int16_t x, z; uint8_t y, shape; };       // units

    const Cloud CLOUDS[Clouds::Count] = {
        { 100, 260, 120, 0 }, { 430,  90, 150, 1 }, { 760, 300, 105, 2 }, { 960, 620, 140, 0 },
        { 600, 560,  96, 1 }, { 250, 640, 160, 2 }, {  60, 880, 112, 1 }, { 420, 900, 135, 0 },
        { 790, 850, 170, 2 }, { 540, 330, 185, 0 }, { 900,  70, 128, 1 },
    };

    // Each is five balls: across, up and along, and how big. Units.
    struct Ball { int8_t x, y, z, r; };

    const Ball SHAPES[3][5] = {
        { { -26, 0, 4, 12 }, { 25, -1, -4, 11 }, { -11, 5, 0, 16 }, { 12, 3, 2, 15 }, { 1, 9, -3, 13 } },
        { { -20, -1, -6, 10 }, { 32, 0, 6, 10 }, { -6, 3, 0, 14 }, { 18, 4, 4, 15 }, { 6, 8, 2, 11 } },
        { { -32, 0, 0, 10 }, { 18, -1, 2, 13 }, { -18, 3, 2, 13 }, { 0, 5, -2, 16 }, { 33, 0, -4, 9 } },
    };

    int32_t nearest(int32_t v) { return (int32_t)((uint32_t)v << (32 - World_Bits)) >> (32 - World_Bits); }

}


Vec3 Clouds::place(uint8_t index, const Camera &camera) {

    const Cloud &c = CLOUDS[index];
    return { camera.at.x + nearest(units(c.x) - camera.at.x), units(c.y), camera.at.z + nearest(units(c.z) - camera.at.z) };

}


void Clouds::draw(uint8_t index, const Camera &camera, const Vec3 &place) {

    struct { int16_t x, y, r; } balls[5];
    uint8_t n = 0;
    int32_t depth = 0;

    for (const Ball &b : SHAPES[CLOUDS[index].shape]) {

        Vec3 seen;
        if (!camera.see({ place.x + units(b.x), place.y + units(b.y), place.z + units(b.z) }, seen)) return;
        if (seen.z < units(14)) continue;

        const int32_t x = camera.screenX(seen), y = camera.screenY(seen);
        int32_t r = units(b.r) * Camera::Focal / seen.z;

        // It parts as the camera reaches it, rather than filling the screen with white.

        if (seen.z < units(64)) r = r * (seen.z - units(14)) / units(50);
        if (r > 150 || x + r < 0 || x - r >= GFX_W || y + r < 0 || y - r >= camera.height) continue;

        balls[n++] = { (int16_t)x, (int16_t)y, (int16_t)r };
        depth = seen.z;

    }

    // Shade first, then the lit tops over it, moved towards the sky: up, wherever the
    // camera's tilt has put it.

    const bool far = depth > units(330);
    const uint8_t shade = far ? Colour::Haze : Colour::Steel;
    const uint8_t middle = Colour::Haze;
    const int32_t upX = camera.facing.right.y, upY = camera.facing.up.y;

    for (uint8_t i = 0; i < n; i++) gfx_fillCircle(balls[i].x, balls[i].y, balls[i].r, shade);

    if (!far) for (uint8_t i = 0; i < n; i++) {
        const int32_t d = balls[i].r / 8;
        gfx_fillCircle(balls[i].x + ((upX * d) >> 14), balls[i].y - ((upY * d) >> 14), balls[i].r - d, middle);
    }

    for (uint8_t i = 0; i < n; i++) {
        const int32_t d = balls[i].r / 4;
        gfx_fillCircle(balls[i].x + ((upX * d) >> 14), balls[i].y - ((upY * d) >> 14), balls[i].r - d, Colour::White);
    }

}
