#include "Game.h"

#include <CHGame.h>
#include "engine/Landscape.h"
#include "entities/Clouds.h"
#include "entities/Particles.h"
#include "images/Sprites.h"
#include "sounds/Sound.h"
#include "utils/Cookie.h"
#include "utils/Palettes.h"

static uint8_t line;            // the menu's
enum : uint8_t { Line_Fly, Line_Stick, Line_Sound, Line_Count };

// ----------------------------------------------------------------------------
//  Behind the title, an ace is after you, over the fields.
//
void Game::title_Init() {

    line = Line_Fly;
    Particles::clear();
    this->player.reset();
    this->player.yaw = (uint16_t)deg(60);
    for (Enemy &enemy : this->enemies) enemy.wait(0);
    this->enemies[0].spawn(this->player, 0, Paint::Ace);
    this->enemies[1].spawn(this->player, 1, Paint::Scout);
    this->balloon.there = false;
    this->hurtFlash = 0;
    Sound::title();

    this->setState(GameState::Title);

}

void Game::title() {

    // The camera flies straight on, turning a little. The planes weave ahead of it, each
    // banked for the way it is going: across by a sine, so banked by the same one.

    this->player.at.y = units(95);
    this->player.speed = Constants::Cruise_Speed;
    this->player.yaw += 14;
    this->player.pitch = -deg(3);
    this->player.roll = deg(3);
    this->player.face();
    this->player.fly();

    this->camera.at = this->player.at;
    this->camera.facing = this->player.facing;
    this->camera.centreX = GFX_W / 2;
    this->camera.centreY = 76;
    this->camera.height = GFX_H;

    const struct { int32_t ahead; uint16_t phase; int32_t up; } planes[3] = {
        { units(26), 0,     -units(1) },                // the ace
        { units(58), 40000, units(5) },                 // a scout, going the other way
        { units(38), 9000,  units(1) },                 // you, just ahead of the ace
    };

    Craft shown[3];

    for (uint8_t i = 0; i < 3; i++) {
        const uint16_t phase = planes[i].phase + this->ticks * 330;
        const int32_t across = sinA(phase), along = cosA(phase);
        const int32_t ahead = planes[i].ahead + ((sinA(phase / 2 + i * 9000) * units(5)) >> 14);
        const Vec3 off = this->player.facing.toWorld({ (across * (ahead / 3)) >> 14, planes[i].up + ((sinA(phase + 9000) * units(2)) >> 14), ahead });
        shown[i].at = { this->player.at.x + off.x, this->player.at.y + off.y, this->player.at.z + off.z };
        shown[i].yaw = this->player.yaw + ((along * deg(24)) >> 14);
        shown[i].roll = -((across * deg(58)) >> 14);
        shown[i].pitch = (cosA(phase + 9000) * deg(9)) >> 14;
        shown[i].face();
    }

    if (this->ticks % 90 > 72 && this->ticks % 3 == 0) {
        const Vec3 &v = shown[0].facing.fwd;
        Particles::add(Particle::Kind::Tracer, { shown[0].at.x + (v.x >> 4), shown[0].at.y + (v.y >> 4), shown[0].at.z + (v.z >> 4) },
                       { v.x >> 4, v.y >> 4, v.z >> 4 }, 14, 0);
    }
    Particles::update();

    drawLandscape(this->camera);
    gfx_wait();

    for (uint8_t i = 0; i < Clouds::Count; i++) {
        const Vec3 place = Clouds::place(i, this->camera);
        Vec3 seen;
        if (this->camera.see(place, seen) && seen.z > units(60)) Clouds::draw(i, this->camera, place);
    }

    for (const Particle &p : Particles::all) {
        Vec3 seen;
        if (p.kind != Particle::Kind::None && this->camera.see(p.at, seen) && seen.z > units(4)) Particles::draw(this->camera, p, seen);
    }

    const uint16_t propeller = this->ticks * deg(67);
    drawPlane(this->camera, shown[1].at, shown[1].facing, Paint::Scout, propeller);
    drawPlane(this->camera, shown[2].at, shown[2].facing, Paint::Player, propeller);
    drawPlane(this->camera, shown[0].at, shown[0].facing, Paint::Ace, propeller);

    // The title drops in: FIGHT just after DOG.

    const int dog = fx::bounce(this->ticks < 32 ? this->ticks : 32, 32);
    const int fight = fx::bounce(this->ticks < 12 ? 0 : this->ticks < 44 ? this->ticks - 12 : 32, 32);
    sprite4(Images::Title_Dog, (GFX_W - Images::Title_Dog_Width) / 2, -36 + (dog * 38) / 256);
    sprite4(Images::Title_Fight, (GFX_W - Images::Title_Fight_Width) / 2, -36 + (fight * 70) / 256);

    // The menu. While the title is dropping in, a button starts at once.

    if (this->ticks < 46) {
        if (chgame.justPressed(A_BUTTON | START_BUTTON)) this->start();
        return;
    }

    fillRound(37, 94, 54, 34, 3, Colour::Hedge);

    const char *words[Line_Count] = {
        "TAKE OFF",
        cookie.upClimbs ? "UP: CLIMB" : "UP: DIVE",
        cookie.sound ? "SOUND: ON" : "SOUND: OFF",
    };

    for (uint8_t i = 0; i < Line_Count; i++) {
        const int y = 97 + i * 8;
        drawCentred(y, words[i], i == line ? ((this->ticks & 16) ? Colour::Gold : Colour::White) : Colour::Haze);
    }

    text35s(GFX_W / 2 - 16, 121, "BEST", Colour::Linen);
    drawScore(GFX_W / 2 + 4, 121, cookie.best, Colour::White, 1);

    if (chgame.justPressed(UP_BUTTON))      { line = (line + Line_Count - 1) % Line_Count; Sound::play(Sound::Effect::Select); }
    if (chgame.justPressed(DOWN_BUTTON))    { line = (line + 1) % Line_Count; Sound::play(Sound::Effect::Select); }

    if (line != Line_Fly && chgame.justPressed(A_BUTTON | LEFT_BUTTON | RIGHT_BUTTON)) {

        if (line == Line_Stick) cookie.upClimbs = !cookie.upClimbs;
        else {
            cookie.sound = !cookie.sound;
            Sound::setOn(cookie.sound);
            if (cookie.sound) Sound::title();
        }
        cookie.save();
        Sound::play(Sound::Effect::Select);

    }
    else if ((line == Line_Fly && chgame.justPressed(A_BUTTON)) || chgame.justPressed(START_BUTTON)) this->start();

}
