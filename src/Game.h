#pragma once

#include <stdint.h>
#include "engine/Camera.h"
#include "entities/Enemy.h"
#include "entities/Player.h"
#include "utils/Constants.h"

enum class GameState : uint8_t {
    Splash,
    Title_Init,
    Title,
    Playing,
    Paused,
    Dying,              // spinning down
    GameOver_Init,
    GameOver
};

// The balloon with the heart.
struct Balloon {
    Vec3 at;
    uint16_t timer;     // until it is back, if it is not there
    bool there;
};

struct Game {

    GameState state;
    uint16_t ticks;                                     // in this state

    Player player;
    Enemy enemies[Constants::Enemy_Count];
    Balloon balloon;
    Camera camera;

    uint8_t hurtFlash;                                  // ticks of red left
    uint8_t behindYou;                                  // ticks of the warning left
    uint8_t hitHP, hitTimer;                            // the enemy last hit: what it has left, and how long to say so
    uint8_t gained;                                     // points just scored
    uint8_t acesSent;
    int16_t chaseRoll;                                  // the chase camera follows the plane's bank slowly
    int16_t chasePitch;
    bool inSight;                                       // an enemy is in the gunsight
    bool newBest;

    void setup();
    void loop();                                        // one tick, and its picture

    void setState(GameState state)                      { this->state = state; this->ticks = 0; }

    // Game_Splash.cpp, Game_Title.cpp, Game_GameOver.cpp
    void splash();
    void title_Init();
    void title();
    void gameOver_Init();
    void gameOver();

    // Game_Play.cpp
    void start();
    void play();
    void paused();
    void dying();
    void updateEnemies();
    void updateBalloon();
    void fire();
    void shootDown(Enemy &enemy);

    // Game_Render.cpp
    void placeCamera();
    void drawWorld(bool withPlayer);
    void drawPlay();                                    // the world, then the cockpit or the dials over it

    // Game_Hud.cpp
    void drawHud();

    uint8_t skill() const                               { return this->player.kills < Constants::Skill_Max ? this->player.kills : Constants::Skill_Max; }

};

// Words in the library's 3 x 5 letters, in the middle of the screen, with a shadow. `size` 1 or 2.
void drawCentred(int y, const char *words, uint8_t colour, uint8_t size = 1);
void drawScore(int x, int y, uint16_t score, uint8_t colour, uint8_t size = 2);         // three figures
