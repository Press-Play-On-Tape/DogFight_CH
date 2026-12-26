#pragma once

#include "Craft.h"

struct Player : Craft {

    uint8_t hp;
    uint16_t score;             // aces count for more
    uint16_t kills;
    uint8_t heat;               // of the guns
    bool jammed;
    uint8_t gunTimer;           // until the next shot
    uint8_t flash;              // ticks of muzzle flash left
    uint16_t propeller;
    bool low;                   // too near the ground: PULL UP

    int32_t loopLeft;           // looping the loop: how much of the circle is to come. 0: not looping
    uint8_t tapTimer;           // since climb was pressed: again before it runs out is a loop
    bool climbHeld;
    uint8_t tooHigh;            // ticks left of saying there is no room to loop

    bool looping() const        { return this->loopLeft > 0; }

    void reset();
    void steer(uint8_t buttons, bool upClimbs);
    void loop();                        // a tick of one
    bool pullTrigger(bool held);        // true: a shot is fired this tick

};
