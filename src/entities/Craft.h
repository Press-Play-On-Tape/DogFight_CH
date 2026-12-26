#pragma once

#include "../engine/Maths.h"

// Anything that flies.
struct Craft {

    Vec3 at;                    // Q8
    uint16_t yaw;
    int16_t pitch;              // + nose up
    int16_t roll;               // + banked right
    int16_t speed;              // Q8 a tick
    Facing facing;              // from the three angles: face()

    void face()                 { this->facing.set(this->yaw, this->pitch, this->roll); }

    void fly() {
        this->at.x += (this->facing.fwd.x * this->speed) >> 14;
        this->at.y += (this->facing.fwd.y * this->speed) >> 14;
        this->at.z += (this->facing.fwd.z * this->speed) >> 14;
    }

    // Another place as this craft sees it: x to its right, y up, z ahead. Q8.
    Vec3 see(const Vec3 &place) const {
        const Vec3 d = { (place.x - this->at.x) >> 2, (place.y - this->at.y) >> 2, (place.z - this->at.z) >> 2 };
        const Vec3 s = this->facing.see(d);
        return { s.x * 4, s.y * 4, s.z * 4 };
    }

};
