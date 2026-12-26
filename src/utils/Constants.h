#pragma once

#include "../engine/Maths.h"

// What to change to make the game play differently. The game counts ticks, 40 a second.
namespace Constants {

    constexpr uint8_t FrameRate                 = 40;

    constexpr int32_t speed(int32_t perSecond)  { return units(perSecond) / FrameRate; }            // units a second, as Q8 a tick
    constexpr int32_t turn(int32_t perSecond)   { return deg(perSecond) / FrameRate; }              // degrees a second, as an angle a tick
    constexpr uint16_t seconds(int32_t tenths)  { return (uint16_t)(tenths * FrameRate / 10); }     // tenths of a second, as ticks


    // The player ..

    constexpr int32_t Cruise_Speed              = speed(42);
    constexpr int32_t Boost_Speed               = speed(66);
    constexpr int32_t Bank_Max                  = deg(62);          // held hard over
    constexpr uint8_t Bank_Slew                 = 8;                // how gently the bank follows the stick
    constexpr int32_t Turn_Rate                 = turn(74);         // at Bank_Max: the turn comes from the bank
    constexpr int32_t Pitch_Rate                = turn(62);
    constexpr int32_t Pitch_Max                 = deg(48);
    constexpr uint8_t Loop_Taps                 = 11;               // ticks: climb pressed twice within this is a loop
    constexpr int32_t Loop_Rate                 = turn(90);         // so 4 seconds
    constexpr int32_t Loop_Speed                = speed(56);        // on average: ..
    constexpr int32_t Loop_Speed_Swing          = speed(12);        // .. faster at the bottom, slower at the top
    constexpr int32_t Loop_Height               = units(72);        // follows from the speed and the rate

    constexpr int32_t Altitude_Min              = units(14);
    constexpr int32_t Altitude_Warn             = units(30);
    constexpr int32_t Altitude_Max              = units(190);
    constexpr int32_t Altitude_Start            = units(80);

    constexpr uint8_t Player_HP                 = 15;               // three hearts of five
    constexpr uint8_t Player_Hit                = 2;
    constexpr uint8_t Heart_HP                  = 5;                // mended by a balloon


    // The player's guns ..

    constexpr uint8_t Gun_Ticks                 = 5;                // between shots: 8 a second
    constexpr int32_t Gun_Range                 = units(270);
    constexpr int32_t Gun_Spread                = units(4);         // how close a shot must pass ..
    constexpr uint8_t Gun_Spread_Far            = 42;               // .. and one unit more for every 42 of distance
    constexpr uint8_t Heat_Max                  = 200;
    constexpr uint8_t Heat_Shot                 = 9;                // about 4 seconds of fire
    constexpr uint8_t Heat_Cool                 = 2;                // a tick, when not firing
    constexpr uint8_t Heat_Ready                = 90;               // jammed guns work again at this


    // The enemies ..

    constexpr uint8_t Enemy_Count               = 5;                // the most in the sky at once
    constexpr uint8_t Enemy_Start               = 2;                // at the start ..
    constexpr uint8_t Enemy_Kills_Each          = 4;                // .. and one more for every four shot down
    constexpr uint8_t Enemy_HP                  = 5;
    constexpr uint8_t Veteran_HP                = 7;
    constexpr uint8_t Ace_HP                    = 10;
    constexpr uint8_t Veteran_From              = 6;                // kills before veterans come
    constexpr uint8_t Ace_Every                 = 10;               // an ace after every ten
    constexpr uint8_t Ace_Score                 = 3;
    constexpr int32_t Enemy_Speed               = speed(34);
    constexpr int32_t Enemy_Speed_Behind        = speed(46);        // to catch up from behind
    constexpr int32_t Enemy_Near                = units(80);        // ahead of the player, they are slower the further off they are: from here ..
    constexpr int32_t Enemy_Far                 = units(240);       // .. to here, and beyond
    constexpr int32_t Enemy_Far_Slower          = 25;               // per cent, by then
    constexpr int32_t Enemy_Bank_Max            = deg(65);
    constexpr int32_t Enemy_Roll_Rate           = turn(130);
    constexpr int32_t Enemy_Turn_Rate           = turn(42);         // at Enemy_Bank_Max
    constexpr int32_t Enemy_Pitch_Rate          = turn(34);
    constexpr int32_t Enemy_Pitch_Max           = deg(32);
    constexpr int32_t Enemy_Fly_On              = units(150);       // once past the player, they turn back from this far away ..
    constexpr uint16_t Enemy_Fly_On_Least       = seconds(20);      // .. and after this long at least ..
    constexpr uint16_t Enemy_Fly_On_Most        = seconds(55);      // .. and at most
    constexpr uint8_t Skill_Max                 = 40;               // kills until they are at their best (half as fast again)

    constexpr int32_t Enemy_Range               = units(190);       // they fire within this
    constexpr uint8_t Enemy_Burst               = 4;                // shots
    constexpr uint16_t Enemy_Reload             = seconds(13);
    constexpr uint16_t Enemy_Reload_Hit         = seconds(32);      // after hitting the player
    constexpr uint16_t Enemy_Respawn            = seconds(20);
    constexpr int32_t Enemy_Spawn_Distance      = units(360);
    constexpr int32_t Enemy_Lost_Distance       = units(800);       // too far away: it comes back somewhere nearer

    constexpr uint16_t Balloon_Respawn          = seconds(90);


    // The radar ..

    constexpr int32_t Radar_Range               = units(320);

}

// Where things are on the screen.
namespace Layout {

    // The cockpit view ..

    constexpr uint8_t Cockpit_View_H            = 100;              // the 3D view is behind the dashboard below this
    constexpr uint8_t Cockpit_Y                 = 82;               // art/Cockpit.png
    constexpr uint8_t Cockpit_Centre_Y          = 50;               // straight ahead
    constexpr uint8_t Gun_Left_X = 51, Gun_Right_X = 76, Gun_Y = 81;

    constexpr uint8_t Score_X = 6, Score_Y = 102;
    constexpr uint8_t Hearts_X = 4, Hearts_Y = 114, Heart_Step = 10;
    constexpr uint8_t Heat_X = 32, Heat_Y = 102, Heat_H = 10;
    constexpr uint8_t Horizon_X = 52, Horizon_Y = 113, Horizon_R = 10;
    constexpr uint8_t Altimeter_X = 78, Altimeter_Y = 113, Altimeter_R = 8;
    constexpr uint8_t Radar_X = 111, Radar_Y = 113, Radar_R = 12;

    // The chase view: the dials float over it.

    constexpr uint8_t Chase_Centre_Y            = 58;
    constexpr uint8_t Chase_Score_X = 3, Chase_Score_Y = 3;
    constexpr uint8_t Chase_Hearts_Y            = 116;

}
