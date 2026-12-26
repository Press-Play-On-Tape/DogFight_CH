#pragma once

#include <stdint.h>

// The game's sounds (the tables are in Sounds.h, compiled in Sound.cpp alone).
namespace Sound {

    enum class Effect : uint8_t { Select, Gun, Enemy_Gun, Strike, Jammed, PullUp, Hurt, Behind, Mended, Explode, Fall, Crash, Loop, Letter, COUNT };

    void begin(bool on);
    void setOn(bool on);
    void play(Effect effect);
    void title();
    void takeOff();
    void gameOver(bool best);
    void stop();

}
