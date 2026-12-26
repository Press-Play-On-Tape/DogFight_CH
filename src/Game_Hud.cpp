#include "Game.h"

#include <CHGame.h>
#include "images/Sprites.h"
#include "utils/Cookie.h"
#include "utils/Palettes.h"

using namespace Constants;

static void drawRadar(const Game &game, int cx, int cy) {

    // Where the view reaches.

    for (int8_t i = 3; i <= Layout::Radar_R - 2; i += 2) {
        gfx_pixel(cx - i / 2, cy - i, Colour::Grass);
        gfx_pixel(cx + i / 2, cy - i, Colour::Grass);
    }

    const uint16_t yaw = game.player.yaw;
    const int32_t s = sinA(yaw), c = cosA(yaw);

    auto blip = [&](const Vec3 &at, uint8_t colour) {

        const int32_t dx = (at.x - game.player.at.x) >> 4, dz = (at.z - game.player.at.z) >> 4;
        int32_t x = (((dx * c - dz * s) >> 14) * Layout::Radar_R) / (Radar_Range >> 4);
        int32_t y = (((dx * s + dz * c) >> 14) * Layout::Radar_R) / (Radar_Range >> 4);

        // Out of range: on the rim, on its side.

        const int32_t d = distance(x, y);
        if (d > Layout::Radar_R - 1) { x = x * (Layout::Radar_R - 1) / d; y = y * (Layout::Radar_R - 1) / d; }
        gfx_fillRect(cx + x - 1, cy - y - 1, 2, 2, colour);

    };

    if (game.balloon.there && (game.ticks & 16)) blip(game.balloon.at, Colour::White);
    for (const Enemy &e : game.enemies) if (e.flying()) blip(e.at, e.paint == Paint::Ace ? Colour::Gold : Colour::Red);

    gfx_pixel(cx, cy, Colour::White);
    gfx_pixel(cx, cy + 1, Colour::White);

}


static void drawHearts(const Game &game, int x, int y) {

    // Three hearts of five. The one in use is part full, and beats when it is the last.

    for (uint8_t i = 0; i < 3; i++) {

        const int hp = clampTo<int>(game.player.hp - i * 5, 0, 5);
        const int hx = x + i * Layout::Heart_Step;

        if (hp < 5) sprite4(Images::Heart_Empty, hx, y);
        if (hp == 0 || (i == 0 && hp < 4 && (game.ticks & 8))) continue;

        gfx_setClip(hx, y, hp == 5 ? Images::Heart_Width : 1 + hp * 2, Images::Heart_Height);
        sprite4(Images::Heart, hx, y);
        gfx_resetClip();

    }

}


static void drawHeat(const Game &game, int x, int y, int h) {

    const Player &p = game.player;
    const int hot = p.heat * h / Heat_Max;
    gfx_fillRect(x, y, 3, h, Colour::Gunmetal);
    gfx_fillRect(x, y + h - hot, 3, hot, p.jammed ? ((game.ticks & 4) ? Colour::White : Colour::Red) : p.heat > Heat_Max * 2 / 3 ? Colour::Red : Colour::Gold);

}


// The artificial horizon: the ground's half of it, tilted as the ground is.
static void drawHorizonDial(const Player &p) {

    constexpr int R = Layout::Horizon_R;
    const int32_t across = p.facing.right.y, up = p.facing.up.y, ahead = p.facing.fwd.y * 16;

    for (int y = -R + 1; y < R; y++) {
        for (int x = -R + 1; x < R; x++) {
            if (x * x + y * y >= R * R - 8) continue;
            const int32_t rise = across * x - up * y + ahead;
            if (rise < 0) gfx_pixel(Layout::Horizon_X + x, Layout::Horizon_Y + y, rise > -One ? Colour::White : Colour::Wood);
        }
    }

    gfx_hline(Layout::Horizon_X - 6, Layout::Horizon_Y, 4, Colour::Gold);
    gfx_hline(Layout::Horizon_X + 3, Layout::Horizon_Y, 4, Colour::Gold);
    gfx_pixel(Layout::Horizon_X, Layout::Horizon_Y, Colour::Gold);

}


static void drawAltimeter(const Player &p) {

    const uint16_t angle = (uint16_t)((p.at.y >> 8) * 65536 / 220);
    const int x = Layout::Altimeter_X + ((sinA(angle) * (Layout::Altimeter_R - 1)) >> 14);
    const int y = Layout::Altimeter_Y - ((cosA(angle) * (Layout::Altimeter_R - 1)) >> 14);
    gfx_line(Layout::Altimeter_X, Layout::Altimeter_Y, x, y, p.at.y < Altitude_Warn ? Colour::Red : Colour::White);

}


// ----------------------------------------------------------------------------
//  An arrow at the edge of the view, to the nearest enemy, when none can be seen.
//
static void drawPointer(const Game &game) {

    const Camera &c = game.camera;
    const Enemy *nearest = nullptr;
    int32_t range = units(900);

    for (const Enemy &e : game.enemies) {

        if (!e.flying()) continue;
        Vec3 seen;
        if (!c.see(e.at, seen)) continue;

        if (seen.z > units(3)) {
            const int32_t x = c.screenX(seen), y = c.screenY(seen);
            if (x > 0 && x < GFX_W && y > 4 && y < c.height && seen.z < units(400)) return;
        }

        const int32_t d = distance(e.at.x - game.player.at.x, e.at.z - game.player.at.z);
        if (d < range) { range = d; nearest = &e; }

    }

    if (!nearest) return;

    Vec3 seen;
    c.see(nearest->at, seen);

    // Behind, up and down say little: left or right is what is wanted.

    const uint16_t way = bearing(seen.x, seen.z > 0 ? seen.y : seen.y / 4);         // 0 is up, clockwise
    const int x = GFX_W / 2 + ((sinA(way) * 46) >> 14);
    const int y = c.centreY - ((cosA(way) * 34) >> 14);
    spriteRot(Images::Arrow, Images::Arrow_Width / 2, Images::Arrow_Height / 2, x, y, (uint8_t)((way >> 8) - 64), 256, RM_ID);

}


void Game::drawHud() {

    const Player &p = this->player;
    const bool cockpit = !cookie.chase;
    const bool dying = this->state == GameState::Dying;

    // Is an enemy in the sight? The guns' own test, near enough.

    this->inSight = false;
    for (const Enemy &e : this->enemies) {
        if (!e.flying()) continue;
        const Vec3 seen = p.see(e.at);
        const int32_t near = Gun_Spread + seen.z / Gun_Spread_Far;
        if (seen.z > units(4) && seen.z < Gun_Range && absOf(seen.x) < near && absOf(seen.y) < near) this->inSight = true;
    }

    if (cockpit) {

        sprite4(Images::Cockpit_Strut, 14, 6);
        sprite4(Images::Cockpit_Strut, GFX_W - 14 - Images::Cockpit_Strut_Width, 6, nullptr, 256, SPR_FLIP_H);
        sprite4(Images::Cockpit_Wing, 0, 0);

    }

    if (!dying) {

        // Where the guns point: straight ahead of the plane.

        const Vec3 far = { p.at.x + (p.facing.fwd.x * 200 >> 6), p.at.y + (p.facing.fwd.y * 200 >> 6), p.at.z + (p.facing.fwd.z * 200 >> 6) };
        Vec3 seen;

        if (this->camera.see(far, seen) && seen.z > units(10)) {
            const uint8_t *sight = this->inSight ? Images::Sight_Hit : Images::Sight;
            sprite4(sight, this->camera.screenX(seen) - Images::Sight_Width / 2, this->camera.screenY(seen) - Images::Sight_Height / 2);
        }

        drawPointer(*this);

    }

    if (cockpit) {

        sprite4(Images::Cockpit, 0, Layout::Cockpit_Y);
        drawScore(Layout::Score_X, Layout::Score_Y, p.score, Colour::Linen);
        drawHeat(*this, Layout::Heat_X, Layout::Heat_Y, Layout::Heat_H);
        drawHearts(*this, Layout::Hearts_X, Layout::Hearts_Y);
        drawHorizonDial(p);
        drawAltimeter(p);
        drawRadar(*this, Layout::Radar_X, Layout::Radar_Y);

    }
    else {

        drawScore(Layout::Chase_Score_X, Layout::Chase_Score_Y, p.score, Colour::White);
        drawHearts(*this, Layout::Hearts_X - 2, Layout::Chase_Hearts_Y);
        drawHeat(*this, Layout::Hearts_X + 33, Layout::Chase_Hearts_Y, Layout::Heat_H);
        sprite4(Images::Radar, Layout::Radar_X - Images::Radar_Width / 2, Layout::Radar_Y - Images::Radar_Height / 2);
        drawRadar(*this, Layout::Radar_X, Layout::Radar_Y);

    }

    if (dying) return;

    // One message at a time, the most urgent.

    if (this->behindYou) {
        if (this->behindYou & 4) drawCentred(12, "BEHIND YOU!", Colour::White, 1);
        else drawCentred(12, "BEHIND YOU!", Colour::Gold, 1);
    }
    else if (p.low) {
        if (this->ticks & 8) drawCentred(12, "PULL UP!", Colour::White, 1);
    }
    else if (this->hitTimer) {

        // What the enemy just hit has left, or the points for it.

        if (this->gained > 1) drawCentred(12, "ACE DOWN! +3", Colour::Gold);
        else if (this->gained) drawCentred(12, "SHOT DOWN!", Colour::Gold);
        else for (uint8_t i = 0; i < this->hitHP; i++) {
            const int x = GFX_W / 2 - this->hitHP * 2 + i * 4;
            gfx_fillRect(x, 11, 4, 5, Colour::Black);
            gfx_fillRect(x + 1, 12, 2, 3, Colour::Red);
        }

    }
    else if (p.tooHigh) drawCentred(12, "TOO HIGH TO LOOP", Colour::White);
    else if (p.jammed && (this->ticks & 8)) drawCentred(12, "GUNS TOO HOT", Colour::White);

}
