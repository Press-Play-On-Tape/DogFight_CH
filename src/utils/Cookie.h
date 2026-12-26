#pragma once

#include <stdint.h>

// What is remembered: a save:: record in flash. save() only marks it changed:
// flush() writes it, clear of the screen's DMA.
struct Cookie {

    uint16_t best;              // the highest score
    uint8_t sound;              // 1: on
    uint8_t upClimbs;           // 1: UP climbs. 0: UP dives, as a stick does
    uint8_t chase;              // 1: the view from behind the plane

    void load();
    void save();
    void flush();

};

extern Cookie cookie;
