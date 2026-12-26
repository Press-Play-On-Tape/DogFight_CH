#pragma once

#include "Maths.h"

// Where the picture is seen from.
struct Camera {

    static constexpr int32_t Focal = 110;       // pixels: a view 60 degrees wide

    Vec3 at;                                    // Q8
    Facing facing;
    int16_t centreX, centreY;                   // the pixel straight ahead
    uint8_t height;                             // rows of the screen it fills, from the top

    // A place in the world as seen from here, Q8: x right, y up, z ahead.
    // False if it is too far away to matter.
    bool see(const Vec3 &place, Vec3 &out) const;

    // To the screen. The place must be ahead (z > 0).
    int32_t screenX(const Vec3 &seen) const     { return this->centreX + seen.x * Focal / seen.z; }
    int32_t screenY(const Vec3 &seen) const     { return this->centreY - seen.y * Focal / seen.z; }

};
