#include "Game.h"

#include <CHGame.h>
#include "entities/Particles.h"
#include "sounds/Sound.h"
#include "utils/Cookie.h"

using namespace Constants;

void Game::start() {

    Particles::clear();
    this->player.reset();

    for (uint8_t i = 0; i < Enemy_Count; i++) this->enemies[i].wait(seconds(5) + i * seconds(20));

    this->balloon.there = false;
    this->balloon.timer = seconds(120);
    this->hurtFlash = 0;
    this->behindYou = 0;
    this->hitTimer = 0;
    this->gained = 0;
    this->acesSent = 0;
    this->chaseRoll = 0;
    this->chasePitch = 0;
    this->newBest = false;

    chgame.clearButtonState();
    Sound::stop();
    Sound::takeOff();
    this->setState(GameState::Playing);

}


void Game::play() {

    if (chgame.justPressed(START_BUTTON)) {
        this->setState(GameState::Paused);
        this->drawPlay();
        return;
    }

    if (chgame.justPressed(SELECT_BUTTON)) {
        cookie.chase = !cookie.chase;
        cookie.save();
    }

    this->player.steer(chgame.buttons(), cookie.upClimbs);
    if (this->player.low && this->ticks % 24 == 0) Sound::play(Sound::Effect::PullUp);

    this->updateEnemies();
    this->updateBalloon();
    if (this->player.pullTrigger(chgame.pressed(B_BUTTON))) this->fire();

    // Badly damaged: smoke streams from the engine.

    if (this->player.hp <= 4 && this->ticks % 5 == 0) {
        const Vec3 &f = this->player.facing.fwd;
        Particles::smoke({ this->player.at.x + (f.x >> 5), this->player.at.y + (f.y >> 5), this->player.at.z + (f.z >> 5) }, 12);
    }

    Particles::update();

    if (this->behindYou) this->behindYou--;
    if (this->hitTimer) this->hitTimer--;

    if (this->player.hp == 0) {
        this->setState(GameState::Dying);
        Particles::explode(this->player.at, false);
        Sound::play(Sound::Effect::Fall);
    }

    this->drawPlay();

}


void Game::paused() {

    this->drawPlay();
    drawCentred(44, "PAUSED", 1, 2);

    if (chgame.justPressed(START_BUTTON | A_BUTTON | B_BUTTON)) {
        chgame.clearButtonState();
        this->setState(GameState::Playing);
    }

}


// ----------------------------------------------------------------------------
//  Shot down: out of control, down to the ground.
//
void Game::dying() {

    Player &p = this->player;

    p.roll += turn(150);
    p.yaw += turn(40);
    if (p.pitch > Pitch_Max)        p.pitch -= turn(150);                           // hit while looping: it falls out of it
    else if (p.pitch < -deg(58))    p.pitch += turn(150);
    else                            p.pitch = max<int32_t>(p.pitch - turn(40), -deg(56));
    p.loopLeft = 0;
    if (p.speed < speed(80)) p.speed += 8;
    p.face();
    p.fly();
    p.propeller += deg(20);

    if (this->ticks % 3 == 0) Particles::smoke(p.at, 28);

    this->updateEnemies();
    Particles::update();

    if (p.at.y < units(5)) {
        p.at.y = units(2);
        this->hurtFlash = 8;
        Particles::explode(p.at, true);
        Particles::explode({ p.at.x, p.at.y + units(3), p.at.z }, true);
        Sound::play(Sound::Effect::Crash);
        this->setState(GameState::GameOver_Init);
    }

    this->drawPlay();

}


void Game::updateEnemies() {

    const uint8_t wanted = min<int32_t>(Enemy_Count, Enemy_Start + this->player.kills / Enemy_Kills_Each);
    const bool playing = this->state == GameState::Playing;

    for (uint8_t i = 0; i < Enemy_Count; i++) {

        Enemy &enemy = this->enemies[i];

        if (enemy.state == Enemy::State::Waiting) {

            if (i >= wanted || !playing) continue;
            if (enemy.timer) { enemy.timer--; continue; }

            Paint paint = Paint::Scout;
            if (this->player.kills / Ace_Every > this->acesSent) { paint = Paint::Ace; this->acesSent++; }
            else if (this->player.kills >= Veteran_From && (randomBits() & 1)) paint = Paint::Veteran;

            enemy.spawn(this->player, i, paint);
            continue;

        }

        const Enemy::Shot shot = enemy.update(this->player, this->skill());

        if (enemy.state == Enemy::State::Falling) {

            if (this->ticks % 3 == 0) Particles::smoke(enemy.at, 26);

            if (enemy.at.y < units(3)) {
                enemy.at.y = units(3);
                Particles::explode(enemy.at, true);
                if (distance(enemy.at.x - this->player.at.x, enemy.at.z - this->player.at.z) < units(250)) Sound::play(Sound::Effect::Explode);
                enemy.wait(Enemy_Respawn);
            }
            continue;

        }

        if (enemy.hp <= 2 && this->ticks % 6 == 0) Particles::smoke(enemy.at, 14);

        if (shot == Enemy::Shot::None || !playing) continue;

        // A tracer, at the player or just past them.

        const Vec3 seen = this->player.see(enemy.at);
        Vec3 aim = this->player.at;
        if (shot == Enemy::Shot::Missed) {
            aim.x += units(randomBetween(-6, 7));
            aim.y += units(randomBetween(3, 8)) * ((randomBits() & 1) ? 1 : -1);
            aim.z += units(randomBetween(-6, 7));
        }
        const int32_t ticksAway = max<int32_t>(1, distance(distance(seen.x, seen.z), seen.y) / speed(320));
        const Vec3 velocity = {
            clampTo<int32_t>((aim.x - enemy.at.x) / ticksAway, -30000, 30000),
            clampTo<int32_t>((aim.y - enemy.at.y) / ticksAway, -30000, 30000),
            clampTo<int32_t>((aim.z - enemy.at.z) / ticksAway, -30000, 30000)
        };
        Particles::add(Particle::Kind::Enemy_Tracer, enemy.at, velocity, min<int32_t>(40, ticksAway + 4), 0);
        Sound::play(Sound::Effect::Enemy_Gun);

        if (shot == Enemy::Shot::Hit) {

            const bool behind = seen.z < 0;
            this->player.hp = this->player.hp > Player_Hit ? this->player.hp - Player_Hit : 0;
            this->hurtFlash = 6;
            if (behind) this->behindYou = seconds(15);
            fx::shake(8, 2);
            Sound::play(behind ? Sound::Effect::Behind : Sound::Effect::Hurt);
            if (this->player.hp == 0) return;

        }

    }

}


void Game::updateBalloon() {

    Balloon &b = this->balloon;

    if (!b.there) {

        if (b.timer) { b.timer--; return; }

        const uint16_t way = this->player.yaw + (uint16_t)randomBetween(-deg(70), deg(70));
        const int32_t away = randomBetween(150, 300);
        b.at = { this->player.at.x + ((sinA(way) * away) >> 6), units(randomBetween(45, 125)), this->player.at.z + ((cosA(way) * away) >> 6) };
        b.there = true;
        return;

    }

    b.at.x += 12;                                           // the wind
    if (distance(b.at.x - this->player.at.x, b.at.z - this->player.at.z) > units(600)) { b.there = false; b.timer = seconds(20); }

}


// ----------------------------------------------------------------------------
//  A shot goes where the plane is pointing. It hits the nearest thing it passes
//  close to.
//
static bool inLine(const Vec3 &seen) {

    if (seen.z < units(4) || seen.z > Gun_Range) return false;
    const int32_t near = Gun_Spread + seen.z / Gun_Spread_Far;
    return absOf(seen.x) < near && absOf(seen.y) < near;

}

void Game::fire() {

    Player &p = this->player;
    const Facing &f = p.facing;

    // Two tracers, from the two guns, meeting far ahead.

    for (int8_t side = -1; side <= 1; side += 2) {
        const Vec3 gun = f.toWorld({ side * units(1), -units(1), units(3) });
        const Vec3 way = f.toWorld({ -side * 8, 9, speed(420) });
        Particles::add(Particle::Kind::Tracer, { p.at.x + gun.x, p.at.y + gun.y, p.at.z + gun.z }, way, 22, 0);
    }

    Sound::play(Sound::Effect::Gun);

    Enemy *target = nullptr;
    int32_t nearest = Gun_Range;

    for (Enemy &enemy : this->enemies) {
        if (!enemy.flying()) continue;
        const Vec3 seen = p.see(enemy.at);
        if (inLine(seen) && seen.z < nearest) { target = &enemy; nearest = seen.z; }
    }

    if (this->balloon.there) {

        const Vec3 seen = p.see(this->balloon.at);

        if (inLine(seen) && seen.z < nearest) {
            p.hp = min<int32_t>(Player_HP, p.hp + Heart_HP);
            Particles::explode(this->balloon.at, false);
            this->balloon.there = false;
            this->balloon.timer = Balloon_Respawn + p.score * 2;
            Sound::play(Sound::Effect::Mended);
            return;
        }

    }

    if (!target) return;

    target->hp--;
    this->hitHP = target->hp;
    this->hitTimer = seconds(12);
    this->gained = 0;
    Particles::add(Particle::Kind::Fire, target->at, { target->facing.fwd.x >> 7, target->facing.fwd.y >> 7, target->facing.fwd.z >> 7 }, 8, 24);
    Particles::add(Particle::Kind::Spark, target->at, { randomBetween(-150, 150), randomBetween(0, 200), randomBetween(-150, 150) }, 16, 0);

    if (target->hp) {
        target->hurt();
        Sound::play(Sound::Effect::Strike);
    }
    else this->shootDown(*target);

}

void Game::shootDown(Enemy &enemy) {

    this->gained = enemy.paint == Paint::Ace ? Ace_Score : 1;
    this->player.score = min<int32_t>(999, this->player.score + this->gained);
    this->player.kills++;
    this->hitTimer = seconds(15);

    Particles::explode(enemy.at, true);
    enemy.fall();
    Sound::play(Sound::Effect::Explode);

}
