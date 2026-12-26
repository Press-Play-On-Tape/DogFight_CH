#include "Game.h"

#include <CHGame.h>
#include "entities/Particles.h"
#include "images/Sprites.h"
#include "sounds/Sound.h"
#include "utils/Cookie.h"
#include "utils/Palettes.h"

namespace {

    // GAME OVER falls in a letter at a time and bounces, as in the original.

    const struct { const uint8_t *picture; uint8_t x; } LETTERS[] = {
        { Images::Letter_G, 0 },  { Images::Letter_A, 15 }, { Images::Letter_M, 30 }, { Images::Letter_E, 46 },
        { Images::Letter_O, 65 }, { Images::Letter_V, 80 }, { Images::Letter_E, 95 }, { Images::Letter_R, 109 },
    };

    constexpr uint8_t Count = 8;
    constexpr int16_t Ground = 24 * 16;                     // Q4 pixels, their tops
    constexpr int16_t Start = -20 * 16;
    constexpr uint8_t Stagger = 9;

    struct { int16_t y, speed; bool settled; } letters[Count];
    uint16_t orbit;

}


void Game::gameOver_Init() {

    for (auto &l : letters) l = { Start, 0, false };
    orbit = this->player.yaw + 32768;
    for (Enemy &e : this->enemies) if (e.flying()) e.burst = 0;

    this->newBest = this->player.score > cookie.best;
    if (this->newBest) {
        cookie.best = this->player.score;
        cookie.save();
    }

    this->setState(GameState::GameOver);

}


void Game::gameOver() {

    // The camera goes round the wreck, which burns.

    Player &p = this->player;
    orbit += 45;

    Camera &c = this->camera;
    c.facing.set(orbit, -deg(16), 0);
    c.at = { p.at.x - ((sinA(orbit) * 62) >> 6), units(24), p.at.z - ((cosA(orbit) * 62) >> 6) };
    c.centreX = GFX_W / 2;
    c.centreY = 62;
    c.height = GFX_H;

    if (this->ticks % 4 == 0) Particles::add(Particle::Kind::Smoke, { p.at.x, p.at.y + units(2), p.at.z }, { 24, randomBetween(60, 100), randomBetween(-8, 8) }, 70, 58);
    if (this->ticks % 5 == 0) Particles::add(Particle::Kind::Fire, { p.at.x + units(randomBetween(-3, 4)), p.at.y, p.at.z + units(randomBetween(-3, 4)) }, { 0, 36, 0 }, 20, 40);

    Particles::update();
    this->drawWorld(false);

    if (this->ticks == 20) Sound::gameOver(this->newBest);

    bool done = true;

    for (uint8_t i = 0; i < Count; i++) {

        auto &l = letters[i];

        if (this->ticks < 30 + i * Stagger) { done = false; continue; }

        if (!l.settled) {

            l.speed += 14;
            l.y += l.speed;

            if (l.y >= Ground) {
                l.y = Ground;
                l.speed = -l.speed * 5 / 10;
                if (l.speed > -36) { l.speed = 0; l.settled = true; }
            }

            done = false;

        }

        sprite4(LETTERS[i].picture, 1 + LETTERS[i].x, l.y >> 4);

    }

    if (!done && !chgame.justPressed(START_BUTTON)) return;

    drawCentred(54, "SCORE", Colour::White);
    drawScore(GFX_W / 2 - 12, 62, p.score, Colour::Linen);

    if (this->newBest) {
        if (this->ticks & 16) drawCentred(78, "NEW BEST!", Colour::Gold);
    }
    else {
        text35s(GFX_W / 2 - 16, 78, "BEST", Colour::Haze);
        drawScore(GFX_W / 2 + 4, 78, cookie.best, Colour::White, 1);
    }

    if (this->ticks & 32) drawCentred(114, "PRESS A", Colour::White);
    if (chgame.justPressed(A_BUTTON | START_BUTTON)) this->setState(GameState::Title_Init);

}
