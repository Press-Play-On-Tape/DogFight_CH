#pragma once

#include <stdint.h>

// -----------------------------------------------------------------------------
//  Fixed-point maths: CHGame's chip has no floating point.
//
//  Angles:     16 bits a turn (65536 = 360 degrees), so they wrap by themselves.
//  Sines:      Q14 (16384 = 1).
//  Distances:  Q8 (256 = one unit, about a metre).
//
//  The world:  +X east, +Y up, +Z north. Yaw 0 is north, a quarter turn is east,
//              as in the original. Pitch is + for nose up, roll + for a bank to
//              the right.
// -----------------------------------------------------------------------------

constexpr int32_t One = 16384;                                          // 1 in Q14

constexpr int32_t deg(int32_t degrees)      { return degrees * 65536 / 360; }
constexpr int32_t units(int32_t u)          { return u * 256; }

template <class T> inline T clampTo(T v, T lo, T hi)  { return v < lo ? lo : v > hi ? hi : v; }
template <class T> inline T absOf(T v)                { return v < 0 ? -v : v; }

int32_t sinA(uint16_t angle);                                           // Q14
inline int32_t cosA(uint16_t angle)         { return sinA((uint16_t)(angle + 16384)); }
uint16_t bearing(int32_t x, int32_t z);                                 // the yaw that faces (x, z)
uint32_t rootOf(uint32_t v);
int32_t distance(int32_t x, int32_t z);                                 // within 4%, without a root

uint32_t randomBits();
int32_t randomBetween(int32_t lo, int32_t hi);                          // lo ... hi - 1
void seedRandom(uint32_t seed);

struct Vec3 { int32_t x, y, z; };


// Which way something faces: its right, up and forward in the world, Q14.
struct Facing {

    Vec3 right, up, fwd;

    void set(uint16_t yaw, int16_t pitch, int16_t roll);

    // A direction or offset in the world, seen by it: x to its right, y up, z ahead.
    // The offset's length must be under 2^17.
    Vec3 see(const Vec3 &v) const;

    // The other way: from its own axes to the world's.
    Vec3 toWorld(const Vec3 &v) const;

};
