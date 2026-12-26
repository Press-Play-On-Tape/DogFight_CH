#pragma once

#include "../engine/Camera.h"

// Smoke, fire, sparks and tracer bullets.
struct Particle {

    enum class Kind : uint8_t { None, Smoke, Fire, Spark, Tracer, Enemy_Tracer };

    Vec3 at;                    // Q8
    int16_t vx, vy, vz;         // Q8 a tick
    Kind kind;
    uint8_t age, life;          // ticks
    uint8_t size;               // Q4 units

};

namespace Particles {

    constexpr uint8_t Count = 48;
    extern Particle all[Count];

    void clear();
    void add(Particle::Kind kind, const Vec3 &at, const Vec3 &velocity, uint8_t life, uint8_t size);
    void explode(const Vec3 &at, bool big);
    void smoke(const Vec3 &at, uint8_t size);
    void update();
    void draw(const Camera &camera, const Particle &p, const Vec3 &seen);

}
