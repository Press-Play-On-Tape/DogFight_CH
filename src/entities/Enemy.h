#pragma once

#include "../engine/PlaneModel.h"
#include "Craft.h"
#include "Player.h"

struct Enemy : Craft {

    enum class State : uint8_t {
        Waiting,        // not in the sky: until timer runs out
        Attack,         // turning onto the player
        Break,          // past the player, or about to hit them: away, then round again
        Evade,          // the player is on its tail: a hard turn, one way then the other
        Falling         // shot down
    };

    enum class Shot : uint8_t { None, Missed, Hit };

    State state;
    Paint paint;
    uint8_t hp;
    int8_t side;                // which way it turns
    int8_t aim;                 // it flies a little to one side of the player, so that they don't all fly in line
    uint16_t timer;
    int32_t wantHeight;
    uint16_t wantYaw;
    uint16_t reload;
    uint8_t burst;              // shots left in this one
    bool burstHits;
    uint16_t propeller;

    bool flying() const         { return this->state != State::Waiting && this->state != State::Falling; }
    bool visible() const        { return this->state != State::Waiting; }

    void wait(uint16_t ticks)   { this->state = State::Waiting; this->timer = ticks; }
    void spawn(const Player &player, uint8_t index, Paint paint);
    Shot update(const Player &player, uint8_t skill);
    void hurt();
    void fall();

    private:

        void go(State state, uint16_t ticks)    { this->state = state; this->timer = ticks; }
        void turnTowards(uint16_t yaw, int32_t height, int32_t distance, uint8_t skill, bool hard);
        void evade();

};
