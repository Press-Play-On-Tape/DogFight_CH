#include "Maths.h"

static const int16_t QUARTER[65] = {        // sin of 0 ... 90 degrees
        0,   402,   804,  1205,  1606,  2006,  2404,  2801,  3196,  3590,  3981,  4370,  4756,
     5139,  5520,  5897,  6270,  6639,  7005,  7366,  7723,  8076,  8423,  8765,  9102,  9434,
     9760, 10080, 10394, 10702, 11003, 11297, 11585, 11866, 12140, 12406, 12665, 12916, 13160,
    13395, 13623, 13842, 14053, 14256, 14449, 14635, 14811, 14978, 15137, 15286, 15426, 15557,
    15679, 15791, 15893, 15986, 16069, 16143, 16207, 16261, 16305, 16340, 16364, 16379, 16384,
};

int32_t sinA(uint16_t angle) {

    uint32_t a = angle & 0x7FFF;
    if (a > 0x4000) a = 0x8000 - a;

    const uint32_t i = a >> 8;
    int32_t v = QUARTER[i];
    if (a & 0xFF) v += ((QUARTER[i + 1] - v) * (int32_t)(a & 0xFF)) >> 8;

    return (angle & 0x8000) ? -v : v;

}

uint16_t bearing(int32_t x, int32_t z) {

    uint32_t ax = absOf(x), az = absOf(z);
    if (ax == 0 && az == 0) return 0;

    while ((ax | az) >= (1u << 17)) { ax >>= 1; az >>= 1; }

    // The arc tangent of 0 ... 1, within a fifth of a degree.

    const bool steep = ax > az;
    const int32_t r = ((steep ? az : ax) << 14) / (steep ? ax : az);
    int32_t a = (r * (8192 + ((2847 * (One - r)) >> 14))) >> 14;

    if (steep) a = 16384 - a;
    if (z < 0) a = 32768 - a;
    if (x < 0) a = -a;

    return (uint16_t)a;

}

uint32_t rootOf(uint32_t v) {

    uint32_t root = 0, bit = 1u << 30;
    while (bit > v) bit >>= 2;

    for (; bit; bit >>= 2) {
        if (v >= root + bit) { v -= root + bit; root = (root >> 1) + bit; }
        else root >>= 1;
    }

    return root;

}

int32_t distance(int32_t x, int32_t z) {

    x = absOf(x); z = absOf(z);
    const int32_t big = x > z ? x : z, small = x > z ? z : x;
    const int32_t d = big - (big >> 5) + ((small * 13) >> 5);
    return d > big ? d : big;

}

static uint32_t randomState = 0x1917DF01;

void seedRandom(uint32_t seed) { randomState ^= seed * 2654435761u; if (!randomState) randomState = 1; }

uint32_t randomBits() {

    randomState ^= randomState << 13;
    randomState ^= randomState >> 17;
    randomState ^= randomState << 5;
    return randomState;

}

int32_t randomBetween(int32_t lo, int32_t hi) { return lo + (int32_t)((randomBits() >> 8) % (uint32_t)(hi - lo)); }


void Facing::set(uint16_t yaw, int16_t pitch, int16_t roll) {

    const int32_t sy = sinA(yaw), cy = cosA(yaw);
    const int32_t sp = sinA((uint16_t)pitch), cp = cosA((uint16_t)pitch);
    const int32_t sr = sinA((uint16_t)roll), cr = cosA((uint16_t)roll);

    this->fwd = { (sy * cp) >> 14, sp, (cy * cp) >> 14 };

    // Wings level, then rolled: the right wing goes down as the roll goes up.

    const Vec3 r = { cy, 0, -sy };
    const Vec3 u = { -((sy * sp) >> 14), cp, -((cy * sp) >> 14) };

    this->right = { (r.x * cr - u.x * sr) >> 14, (-u.y * sr) >> 14, (r.z * cr - u.z * sr) >> 14 };
    this->up    = { (u.x * cr + r.x * sr) >> 14, ( u.y * cr) >> 14, (u.z * cr + r.z * sr) >> 14 };

}

static inline int32_t dot(const Vec3 &a, const Vec3 &b) { return (a.x * b.x + a.y * b.y + a.z * b.z) >> 14; }

Vec3 Facing::see(const Vec3 &v) const { return { dot(v, this->right), dot(v, this->up), dot(v, this->fwd) }; }

Vec3 Facing::toWorld(const Vec3 &v) const {

    return {
        (v.x * this->right.x + v.y * this->up.x + v.z * this->fwd.x) >> 14,
        (v.x * this->right.y + v.y * this->up.y + v.z * this->fwd.y) >> 14,
        (v.x * this->right.z + v.y * this->up.z + v.z * this->fwd.z) >> 14,
    };

}
