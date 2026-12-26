#include "Cookie.h"

#include <CHGame.h>

Cookie cookie;

static constexpr uint32_t Magic = save::magic("DogF");
static constexpr uint8_t Version = 1;
static bool dirty = false;

void Cookie::load() {

    if (save::load(Magic, Version, *this)) return;

    this->best = 0;
    this->sound = 1;
    this->upClimbs = 0;
    this->chase = 0;

}

void Cookie::save() { dirty = true; }

void Cookie::flush() {

    if (!dirty) return;

    gfx_wait();                 // no DMA while flash is written
    save::store(Magic, Version, *this);
    dirty = false;

}
