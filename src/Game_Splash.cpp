#include "Game.h"

#include <CHGame.h>
#include "images/Sprites.h"
#include "utils/Palettes.h"

// ----------------------------------------------------------------------------
//  The Press Play On Tape splash: Regicide's pictures (art/Splash_*.png),
//  animation and palette (Palettes::Splash, loaded in setup()). The game's
//  palette comes in when it is left.
//
void Game::splash() {

    constexpr int16_t CentreY = 32;
    constexpr uint8_t Step = 16;                            // ticks of each of its four steps

    gfx_wait();
    gfx_clear(0);
    sprite4(Images::Splash_PPOT, 32, CentreY + 17);

    const uint8_t step = (this->ticks / Step) % 4;

    if (step < 2) sprite4(Images::Splash_Arrow, 91, CentreY + 25);

    // The tape's reels turn: the dot goes round, the spindle comes and goes.

    if (step > 0) gfx_pixel(52, CentreY + 29 + step, Palettes::SplashColour::White);
    if (step == 1 || step == 3) sprite4(Images::Splash_Spindle, 45, CentreY + 28);

    if (this->ticks > 20 && chgame.justPressed(A_BUTTON | B_BUTTON | START_BUTTON | SELECT_BUTTON)) {

        seedRandom(micros());
        gfx_clear(0);                                       // nothing of it is seen in the game's colours
        pal::init(Palettes::Game);
        pal::setCycling(false);
        this->setState(GameState::Title_Init);

    }

}
