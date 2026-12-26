#include "Game.h"

#include <CHGame.h>
#include "engine/Landscape.h"
#include "entities/Clouds.h"
#include "entities/Particles.h"
#include "images/Sprites.h"
#include "utils/Cookie.h"
#include "utils/Palettes.h"

void Game::placeCamera() {

    const Player &p = this->player;
    Camera &c = this->camera;

    c.centreX = GFX_W / 2;

    if (!cookie.chase) {
        c.at = p.at;
        c.facing = p.facing;
        c.centreY = Layout::Cockpit_Centre_Y;
        c.height = Layout::Cockpit_View_H;
        return;
    }

    // Behind the plane and a little above. It leans only half as far as the plane, and
    // late, so the plane is seen to bank.

    const bool dying = this->state == GameState::Dying;
    this->chaseRoll += ((dying ? 0 : p.roll / 2) - this->chaseRoll) / 6;
    this->chasePitch += (int16_t)(p.pitch - this->chasePitch) / (p.looping() ? 8 : 4);     // round a loop after it, showing its back

    c.facing.set(p.yaw, this->chasePitch, this->chaseRoll);
    const Vec3 off = c.facing.toWorld({ 0, units(5), -units(20) });
    c.at = { p.at.x + off.x, p.at.y + off.y, p.at.z + off.z };
    if (c.at.y < units(4)) c.at.y = units(4);
    c.centreY = Layout::Chase_Centre_Y;
    c.height = GFX_H;

}


// ----------------------------------------------------------------------------
//  The landscape, then everything over it, from the furthest to the nearest.
//
void Game::drawWorld(bool withPlayer) {

    enum : uint8_t { Thing_Cloud, Thing_Enemy, Thing_Balloon, Thing_Particle, Thing_Player };
    struct Thing { int32_t z; uint8_t kind, index; };

    static Thing things[Clouds::Count + Constants::Enemy_Count + 2 + Particles::Count];
    uint8_t count = 0;
    const Camera &c = this->camera;

    auto add = [&](uint8_t kind, uint8_t index, const Vec3 &place, int32_t nearest) {
        Vec3 seen;
        if (!c.see(place, seen) || seen.z < nearest) return;
        uint8_t i = count++;
        for (; i > 0 && things[i - 1].z < seen.z; i--) things[i] = things[i - 1];
        things[i] = { seen.z, kind, index };
    };

    for (uint8_t i = 0; i < Clouds::Count; i++) add(Thing_Cloud, i, Clouds::place(i, c), units(8));
    for (uint8_t i = 0; i < Constants::Enemy_Count; i++) if (this->enemies[i].visible()) add(Thing_Enemy, i, this->enemies[i].at, units(3));
    if (this->balloon.there) add(Thing_Balloon, 0, this->balloon.at, units(6));
    if (withPlayer) add(Thing_Player, 0, this->player.at, units(3));
    for (uint8_t i = 0; i < Particles::Count; i++) if (Particles::all[i].kind != Particle::Kind::None) add(Thing_Particle, i, Particles::all[i].at, units(3));

    drawLandscape(c);
    gfx_wait();
    gfx_setClip(0, 0, GFX_W, c.height);

    for (uint8_t i = 0; i < count; i++) {

        const uint8_t index = things[i].index;

        switch (things[i].kind) {

            case Thing_Cloud:
                Clouds::draw(index, c, Clouds::place(index, c));
                break;

            case Thing_Enemy: {
                const Enemy &e = this->enemies[index];
                drawPlane(c, e.at, e.facing, e.paint, e.propeller);
                break;
            }

            case Thing_Player:
                drawPlane(c, this->player.at, this->player.facing, Paint::Player, this->player.propeller);
                break;

            case Thing_Balloon: {
                Vec3 seen;
                c.see(this->balloon.at, seen);
                const int32_t x = c.screenX(seen), y = c.screenY(seen);
                const int32_t scale = clampTo<int32_t>(units(12) / 32 * Camera::Focal * 256 / seen.z, 24, 768);     // 12 units across
                if (x > -80 && x < GFX_W + 80 && y > -80 && y < GFX_H + 80)
                    sprite4(Images::Balloon, x - ((Images::Balloon_Width * scale) >> 9), y - ((Images::Balloon_Height * scale) >> 9), nullptr, scale);
                break;
            }

            case Thing_Particle: {
                const Particle &p = Particles::all[index];
                Vec3 seen;
                c.see(p.at, seen);
                Particles::draw(c, p, seen);
                break;
            }

        }

    }

    gfx_resetClip();

}


void Game::drawPlay() {

    this->placeCamera();
    this->drawWorld(cookie.chase);

    if (!cookie.chase && this->player.flash) {
        sprite4(Images::Muzzle, Layout::Gun_Left_X - Images::Muzzle_Width / 2, Layout::Gun_Y - Images::Muzzle_Height / 2);
        sprite4(Images::Muzzle, Layout::Gun_Right_X - Images::Muzzle_Width / 2, Layout::Gun_Y - Images::Muzzle_Height / 2);
    }

    this->drawHud();

    fx::applyShake(0, (cookie.chase ? GFX_H : Layout::Cockpit_View_H) - 1);       // the last row is included
    fx::shakeTick();

}
