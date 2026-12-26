#include "Player.h"

#include <CHGame.h>
#include "../sounds/Sound.h"
#include "../utils/Constants.h"

using namespace Constants;

void Player::reset() {

    this->at = { 0, Altitude_Start, 0 };
    this->yaw = 0;
    this->pitch = 0;
    this->roll = 0;
    this->speed = Cruise_Speed;
    this->hp = Player_HP;
    this->score = 0;
    this->kills = 0;
    this->heat = 0;
    this->jammed = false;
    this->gunTimer = 0;
    this->flash = 0;
    this->propeller = 0;
    this->low = false;
    this->loopLeft = 0;
    this->tapTimer = 0;
    this->climbHeld = false;
    this->tooHigh = 0;
    this->face();

}


// ----------------------------------------------------------------------------
//  A plane turns by banking: the stick rolls it, and the more it is rolled the
//  faster it comes round. Let go and it levels itself.
//
void Player::steer(uint8_t buttons, bool upClimbs) {

    const uint8_t climb = upClimbs ? UP_BUTTON : DOWN_BUTTON;
    const uint8_t dive = upClimbs ? DOWN_BUTTON : UP_BUTTON;

    // Climb, twice quickly: loop the loop, if there is sky enough above.

    const bool pressed = (buttons & climb) && !this->climbHeld;
    this->climbHeld = buttons & climb;
    if (this->tapTimer) this->tapTimer--;
    if (this->tooHigh) this->tooHigh--;
    if (buttons & dive) this->tapTimer = 0;

    if (pressed && !this->looping()) {
        if (!this->tapTimer) this->tapTimer = Loop_Taps;
        else {
            this->tapTimer = 0;
            if (this->at.y + Loop_Height > Altitude_Max) this->tooHigh = seconds(12);
            else {
                this->loopLeft = 65536 - this->pitch;                               // right round, to level
                Sound::play(Sound::Effect::Loop);
            }
        }
    }

    if (this->looping()) { this->loop(); return; }

    const int32_t bank = ((buttons & RIGHT_BUTTON) ? Bank_Max : 0) - ((buttons & LEFT_BUTTON) ? Bank_Max : 0);
    const int32_t change = bank - this->roll;
    this->roll += change / Bank_Slew;
    if (absOf(change) < Bank_Slew) this->roll = bank;

    this->yaw += (Turn_Rate * sinA((uint16_t)this->roll)) / sinA(Bank_Max);

    if (buttons & climb)        this->pitch += Pitch_Rate;
    else if (buttons & dive)    this->pitch -= Pitch_Rate;
    else                        this->pitch -= this->pitch / 24;

    this->pitch = clampTo<int32_t>(this->pitch, -Pitch_Max, Pitch_Max);

    // The ground and the top of the sky push the nose away before they are reached.

    const int32_t room = this->at.y - Altitude_Min;
    const int32_t deepest = deg(2) - room / 4;                                      // 45 degrees at 130 units
    if (this->pitch < deepest) this->pitch += (deepest - this->pitch) / 4 + 1;

    const int32_t ceiling = (Altitude_Max - this->at.y) / 4;
    if (this->pitch > ceiling) this->pitch += (ceiling - this->pitch) / 6 - 1;

    this->low = this->at.y < Altitude_Warn && this->pitch < 0;

    // Faster with the throttle open, and downhill.

    const int32_t want = ((buttons & A_BUTTON) ? Boost_Speed : Cruise_Speed) - ((this->facing.fwd.y * Constants::speed(16)) >> 14);
    this->speed += clampTo<int32_t>((want - this->speed) / 8, -8, 14);

    this->face();
    this->fly();

    if (this->at.y < Altitude_Min) this->at.y = Altitude_Min;
    this->propeller += deg(67);

}


// ----------------------------------------------------------------------------
//  The nose goes on up, over the back and round to level. The pitch wraps as any
//  angle does. The wings level themselves, and the heading stays as it was.
//
//  The speed depends only on how far round it is, so it comes down as far as it
//  went up.
//
void Player::loop() {

    const int32_t step = this->loopLeft < Loop_Rate ? this->loopLeft : Loop_Rate;
    this->loopLeft -= step;
    this->pitch = (int16_t)(this->pitch + step);
    this->roll -= this->roll / Bank_Slew;
    if (absOf((int32_t)this->roll) < Bank_Slew) this->roll = 0;

    const int32_t want = Loop_Speed + ((cosA((uint16_t)this->pitch) * Loop_Speed_Swing) >> 14);
    this->speed += clampTo<int32_t>((want - this->speed) / 8, -8, 14);

    this->low = false;
    this->face();
    this->fly();

    if (this->at.y < Altitude_Min) this->at.y = Altitude_Min;
    this->propeller += deg(67);

}


bool Player::pullTrigger(bool held) {

    if (this->flash) this->flash--;
    if (this->gunTimer) this->gunTimer--;

    if (this->jammed && this->heat <= Heat_Ready) this->jammed = false;

    if (!held || this->jammed) {
        this->heat = this->heat > Heat_Cool ? this->heat - Heat_Cool : 0;
        return false;
    }

    if (this->gunTimer) return false;

    this->gunTimer = Gun_Ticks;
    this->flash = 2;
    this->heat += Heat_Shot;

    if (this->heat >= Heat_Max) {
        this->heat = Heat_Max;
        this->jammed = true;
        Sound::play(Sound::Effect::Jammed);
    }

    return true;

}
