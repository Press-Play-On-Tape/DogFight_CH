#include "Enemy.h"

#include "../utils/Constants.h"

using namespace Constants;

static int32_t skilled(int32_t v, uint8_t skill)    { return v + v * skill / (Skill_Max * 2); }

void Enemy::spawn(const Player &player, uint8_t index, Paint paint) {

    // Mostly ahead of the player, out of sight.

    const uint16_t way = player.yaw + (uint16_t)randomBetween(-deg(110), deg(110));

    this->at.x = player.at.x + ((sinA(way) * (Enemy_Spawn_Distance >> 4)) >> 10);
    this->at.z = player.at.z + ((cosA(way) * (Enemy_Spawn_Distance >> 4)) >> 10);
    this->at.y = clampTo<int32_t>(player.at.y + units(randomBetween(-30, 45)), units(35), units(160));

    this->yaw = way + 32768;
    this->pitch = 0;
    this->roll = 0;
    this->speed = Enemy_Speed;
    this->paint = paint;
    this->hp = paint == Paint::Ace ? Ace_HP : paint == Paint::Veteran ? Veteran_HP : Enemy_HP;
    this->side = (index & 1) ? 1 : -1;
    this->aim = (int8_t)((index % 3) - 1);
    this->reload = seconds(10) + index * 11;
    this->burst = 0;
    this->propeller = (uint16_t)randomBits();
    this->go(State::Attack, 0);
    this->face();

}


// ----------------------------------------------------------------------------
//  As the player's: it can only turn by banking, and rolling takes time. So it
//  can be seen winding up for a turn, and reversing one takes it a moment.
//
void Enemy::turnTowards(uint16_t yaw, int32_t height, int32_t distance, uint8_t skill, bool hard) {

    const int32_t bankMax = Enemy_Bank_Max + (this->paint == Paint::Ace ? deg(12) : 0);
    const int32_t off = (int16_t)(yaw - this->yaw);
    const int32_t bank = clampTo<int32_t>(hard ? off * 8 : off * 2, -bankMax, bankMax);
    this->roll += clampTo<int32_t>(bank - this->roll, -Enemy_Roll_Rate, Enemy_Roll_Rate);

    int32_t rate = skilled(Enemy_Turn_Rate, skill);
    if (this->paint == Paint::Ace) rate += rate / 4;
    this->yaw += (rate * sinA((uint16_t)this->roll)) / sinA(Enemy_Bank_Max);

    height = clampTo<int32_t>(height, units(24), units(170));
    const int16_t climb = (int16_t)bearing(height - this->at.y, distance > units(20) ? distance : units(20));
    const int32_t pitch = clampTo<int32_t>(climb, -Enemy_Pitch_Max, Enemy_Pitch_Max);
    this->pitch += clampTo<int32_t>(pitch - this->pitch, -Enemy_Pitch_Rate, Enemy_Pitch_Rate);

}


void Enemy::evade() {

    this->go(State::Evade, randomBetween(seconds(10), seconds(22)));
    this->side = -this->side;
    this->wantHeight = this->at.y + units(randomBetween(-45, 45));

    // Mostly the way it is already banked, which is the quickest.

    if (randomBits() & 3) this->side = this->roll > 0 ? 1 : -1;
}


Enemy::Shot Enemy::update(const Player &player, uint8_t skill) {

    this->propeller += deg(61);

    if (this->state == State::Falling) {

        // Nose down, spinning, faster and faster.

        this->pitch = clampTo<int32_t>(this->pitch - turn(45), -deg(68), Enemy_Pitch_Max);
        this->roll += turn(210) * this->side;
        this->yaw += turn(50) * this->side;
        if (this->speed < Constants::speed(70)) this->speed += 6;
        this->face();
        this->fly();
        return Shot::None;

    }

    const Vec3 to = { player.at.x - this->at.x, player.at.y - this->at.y, player.at.z - this->at.z };
    const int32_t range = distance(to.x, to.z);
    const uint16_t towards = bearing(to.x, to.z);

    if (range > Enemy_Lost_Distance) {
        const uint8_t hp = this->hp;
        this->spawn(player, (uint8_t)(this->aim + 1), this->paint);
        this->hp = hp;                                                              // flying off is no cure
        return Shot::None;
    }

    const Vec3 seenByPlayer = player.see(this->at);
    const bool ahead = seenByPlayer.z > 0;
    const bool chased = ahead && seenByPlayer.z < units(150)
                     && absOf(seenByPlayer.x) < seenByPlayer.z / 4 && absOf(seenByPlayer.y) < seenByPlayer.z / 4
                     && absOf((int32_t)(int16_t)(this->yaw - player.yaw)) < deg(80);

    if (this->timer) this->timer--;

    switch (this->state) {

        case State::Attack: {

            const uint16_t yaw = towards + this->aim * (range > units(120) ? deg(9) : deg(2));
            this->turnTowards(yaw, player.at.y + this->aim * units(6), range, skill, false);

            const int32_t off = absOf((int32_t)(int16_t)(towards - this->yaw));

            if (range < units(42)) {

                // Nearly on top of them: swerve a little, up or down, and fly on past. If the
                // player is already beside or behind, straight on.

                this->go(State::Break, Enemy_Fly_On_Most + randomBetween(0, seconds(10)));
                this->side = (int16_t)(towards - this->yaw) > 0 ? -1 : 1;
                this->wantYaw = this->yaw + (off < deg(70) ? this->side * randomBetween(deg(15), deg(45)) : 0);
                this->wantHeight = this->at.y + ((this->at.y > player.at.y) ? units(26) : -units(26));

            }
            else if (chased && (int32_t)(randomBits() & 1023) < 14 + skill) {

                this->evade();

            }

            break;

        }

        case State::Break:

            this->turnTowards(this->wantYaw, this->wantHeight, units(40), skill, false);
            if (chased && (int32_t)(randomBits() & 1023) < 14 + skill) this->evade();
            else if (!this->timer || (range > Enemy_Fly_On && this->timer < Enemy_Fly_On_Most - Enemy_Fly_On_Least)) this->go(State::Attack, 0);
            break;

        case State::Evade:

            this->turnTowards(this->yaw + this->side * deg(60), this->wantHeight, units(50), skill, true);

            if (!this->timer) {
                if (chased && (randomBits() & 1)) this->evade();
                else this->go(State::Attack, 0);
            }
            break;

        default:
            break;

    }

    // As in the original, they are slower in front of the player than behind.

    int32_t want = skilled(ahead ? Enemy_Speed : Enemy_Speed_Behind, skill);
    if (ahead) {
        const int32_t off = clampTo<int32_t>(range, Enemy_Near, Enemy_Far) - Enemy_Near;
        want -= want * Enemy_Far_Slower / 100 * (off >> 8) / ((Enemy_Far - Enemy_Near) >> 8);
    }
    if (this->state == State::Evade) want += Constants::speed(4);
    want -= (this->facing.fwd.y * Constants::speed(12)) >> 14;
    this->speed += clampTo<int32_t>(want - this->speed, -4, 4);

    this->face();
    this->fly();


    // Guns: in bursts, when its nose is on the player.

    if (this->burst) {

        if (this->state == State::Evade) { this->burst = 0; this->reload = Enemy_Reload; return Shot::None; }

        if (this->reload) { this->reload--; return Shot::None; }

        this->reload = 5;
        this->burst--;

        if (this->burst == 0) this->reload = this->burstHits ? Enemy_Reload_Hit : Enemy_Reload;
        return (this->burstHits && this->burst == 1) ? Shot::Hit : Shot::Missed;

    }

    if (this->reload) { this->reload--; return Shot::None; }

    if (this->state == State::Attack && range < Enemy_Range) {

        const Vec3 seen = this->see(player.at);

        if (seen.z > units(15) && absOf(seen.x) < seen.z / 5 && absOf(seen.y) < seen.z / 4) {

            // One burst in three hits. A plane turning hard, or looping, is harder to hit, and close up is easier.

            int32_t chance = 28 + skill / 2;
            if (player.looping() || absOf((int32_t)player.roll) > Bank_Max / 2) chance -= 14;
            if (range < units(70)) chance += 10;
            if (this->paint == Paint::Ace) chance += 10;

            this->burst = Enemy_Burst;
            this->burstHits = randomBetween(0, 100) < chance;

        }

    }

    return Shot::None;

}


// Hit, but not down.
void Enemy::hurt() {

    if (this->state != State::Evade && (randomBits() & 3) == 0) this->evade();

}

void Enemy::fall() {

    this->state = State::Falling;
    this->timer = 0;
    this->burst = 0;
    this->side = this->roll >= 0 ? 1 : -1;

}
