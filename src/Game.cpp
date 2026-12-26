#include "Game.h"

#include <CHGame.h>
#include "sounds/Sound.h"
#include "utils/Cookie.h"

void Game::setup() {

    cookie.load();
    Sound::begin(cookie.sound);
    this->hurtFlash = 0;
    this->setState(GameState::Splash);

}


void Game::loop() {

    if (this->ticks < 0xFFFF) this->ticks++;

    switch (this->state) {

        case GameState::Splash:             this->splash();         break;
        case GameState::Title_Init:         this->title_Init();     break;
        case GameState::Title:              this->title();          break;
        case GameState::Playing:            this->play();           break;
        case GameState::Paused:             this->paused();         break;
        case GameState::Dying:              this->dying();          break;
        case GameState::GameOver_Init:      this->gameOver_Init();  break;
        case GameState::GameOver:           this->gameOver();       break;

    }

    // Being hit turns the whole screen red for a moment. (The Arduboy's went negative.)

    gfx_setFade(this->hurtFlash * 24, 0xF800);
    if (this->hurtFlash) this->hurtFlash--;

}


void drawCentred(int y, const char *words, uint8_t colour, uint8_t size) {

    if (size == 1) text35s((GFX_W - text35Width(words)) / 2, y, words, colour);
    else text35x2s((GFX_W - text35x2Width(words)) / 2, y, words, colour);

}

void drawScore(int x, int y, uint16_t score, uint8_t colour, uint8_t size) {

    if (score > 999) score = 999;
    const char words[4] = { (char)('0' + score / 100), (char)('0' + score / 10 % 10), (char)('0' + score % 10), 0 };

    if (size == 1) text35s(x, y, words, colour);
    else text35x2s(x, y, words, colour);

}
