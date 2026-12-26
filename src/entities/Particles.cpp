#include "Particles.h"

#include <CHGame.h>
#include "../utils/Palettes.h"

using Kind = Particle::Kind;

namespace Particles {

    Particle all[Count];
    static uint8_t next = 0;

    void clear() { for (Particle &p : all) p.kind = Kind::None; }

    // When there is no room, the oldest makes way.
    void add(Kind kind, const Vec3 &at, const Vec3 &velocity, uint8_t life, uint8_t size) {

        Particle &p = all[next];
        next = (next + 1) % Count;
        p.at = at;
        p.vx = (int16_t)velocity.x;
        p.vy = (int16_t)velocity.y;
        p.vz = (int16_t)velocity.z;
        p.kind = kind;
        p.age = 0;
        p.life = life;
        p.size = size;

    }

    static Vec3 anyWay(int32_t speed) { return { randomBetween(-speed, speed), randomBetween(-speed, speed), randomBetween(-speed, speed) }; }

    void explode(const Vec3 &at, bool big) {

        const uint8_t fires = big ? 7 : 3;
        for (uint8_t i = 0; i < fires; i++) {
            const Vec3 off = anyWay(big ? units(3) : units(1));
            add(Kind::Fire, { at.x + off.x, at.y + off.y, at.z + off.z }, anyWay(40), randomBetween(12, 26), big ? 56 : 28);
        }
        for (uint8_t i = 0; i < (big ? 8 : 4); i++) add(Kind::Spark, at, anyWay(big ? 260 : 180), randomBetween(14, 30), 0);

    }

    void smoke(const Vec3 &at, uint8_t size) {

        add(Kind::Smoke, at, { randomBetween(-12, 12), 14, randomBetween(-12, 12) }, randomBetween(26, 44), size);

    }

    void update() {

        for (Particle &p : all) {
            if (p.kind == Kind::None) continue;
            if (++p.age >= p.life) { p.kind = Kind::None; continue; }
            p.at.x += p.vx;
            p.at.y += p.vy;
            p.at.z += p.vz;
            if (p.kind == Kind::Spark) p.vy -= 7;
        }

    }

    void draw(const Camera &camera, const Particle &p, const Vec3 &seen) {

        const int32_t x = camera.screenX(seen), y = camera.screenY(seen);

        if (p.kind == Kind::Tracer || p.kind == Kind::Enemy_Tracer) {

            // A streak, from where it was half a tick ago.

            Vec3 before;
            const Vec3 tail = { p.at.x - p.vx / 2, p.at.y - p.vy / 2, p.at.z - p.vz / 2 };
            if (!camera.see(tail, before) || before.z < units(2)) return;
            const int32_t x1 = camera.screenX(before), y1 = camera.screenY(before);
            if (absOf(x) > 400 || absOf(y) > 400 || absOf(x1) > 400 || absOf(y1) > 400) return;
            const uint8_t colour = p.kind == Kind::Tracer ? Colour::Gold : Colour::White;
            gfx_line(x, y, x1, y1, colour);
            if (seen.z < units(90)) gfx_line(x, y + 1, x1, y1 + 1, p.kind == Kind::Tracer ? Colour::White : Colour::Red);
            return;

        }

        if (x < -60 || x > GFX_W + 60 || y < -60 || y > GFX_H + 60) return;

        if (p.kind == Kind::Spark) {
            gfx_fillRect(x, y, seen.z < units(60) ? 2 : 1, seen.z < units(60) ? 2 : 1, (p.age & 2) ? Colour::Gold : Colour::Black);
            return;
        }

        // Fire bursts out and shrinks; smoke spreads and then thins.

        const int32_t t = p.age * 16 / p.life;                                              // 0 ... 15
        const int32_t grow = p.kind == Kind::Fire ? (t < 5 ? 6 + t * 2 : 16 - (t - 5)) : (t < 11 ? 5 + t : 16 - (t - 11) * 3);
        const int32_t r = clampTo<int32_t>(p.size * grow * Camera::Focal / seen.z, 0, 44);     // Q4 units * Q4 / Q8

        if (p.kind == Kind::Fire) {
            gfx_fillCircle(x, y, r, t < 9 ? Colour::Red : t < 12 ? Colour::Maroon : Colour::Gunmetal);
            if (t < 11 && r > 1) gfx_fillCircle(x, y, r * 3 / 4, t < 8 ? Colour::Gold : Colour::Red);
            if (t < 6 && r > 2) gfx_fillCircle(x, y, r / 2, Colour::White);
        }
        else {
            gfx_fillCircle(x, y, r, t < 4 ? Colour::Black : t < 10 ? Colour::Gunmetal : Colour::Steel);
        }

    }

}
