#include "Camera.h"

bool Camera::see(const Vec3 &place, Vec3 &out) const {

    constexpr int32_t Far = units(1100);

    const Vec3 d = { place.x - this->at.x, place.y - this->at.y, place.z - this->at.z };
    if (absOf(d.x) > Far || absOf(d.y) > Far || absOf(d.z) > Far) return false;

    // Two bits fewer while it is turned, so that nothing overflows.

    out = this->facing.see({ d.x >> 2, d.y >> 2, d.z >> 2 });
    out.x *= 4; out.y *= 4; out.z *= 4;

    return true;

}
