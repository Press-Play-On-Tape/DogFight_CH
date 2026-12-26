// Flies Dog Fight on this computer: see run.sh. The sketch itself is included,
// so its own setup() and loop() run, a tick at a time.
#include <functional>
#include <map>
#include <string>
#include "DogFight_CH.ino"
#include "src/entities/Particles.h"

// --- the board: what CHGfx.cpp, Debug.cpp and the chip do ---------------------------

static uint32_t now = 0;
static uint8_t held = 0;
uint32_t micros() { return now; }
uint8_t chgame_readButtons() { return held; }
bool framebufferKept();                             // framebuffer.cpp
void framebufferGuard();
static uint8_t scratch[1024];
uint8_t *gfx_chunkScratch() { return scratch; }
void gfx__begin(uint8_t, uint8_t) {}
void gfx__begin12(uint8_t) {}
void gfx_wait() {}
void gfx_waitRow(int) {}
int gfx_flushRow() { return GFX_H; }
bool gfx__paletteTake(uint16_t out[16]);
static uint16_t shown[16];
static uint8_t glass[GFX_FB_BYTES];
void gfx_flushAsync() { gfx__paletteTake(shown); memcpy(glass, gfx_fb, sizeof glass); }
namespace dbg { void begin(const char *) {} void poll() {} }

static void fail(const std::string &what) { fprintf(stderr, "FAILED at tick %u: %s\n", chgame.frameCount, what.c_str()); exit(1); }
#define expect(ok, what) do { if (!(ok)) fail(what); } while (0)

static void shot(const std::string &name) {
    FILE *f = fopen(("shots/" + name + ".ppm").c_str(), "wb");
    fprintf(f, "P6 128 128 255\n");
    for (int y = 0; y < 128; y++) for (int x = 0; x < 128; x++) {
        const uint8_t two = glass[y * GFX_FB_STRIDE + x / 2];
        const uint16_t c = shown[(x & 1) ? two >> 4 : two & 15];
        const uint8_t rgb[3] = { (uint8_t)((c >> 12) * 17), (uint8_t)((c >> 7 & 15) * 17), (uint8_t)((c >> 1 & 15) * 17) };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
}

static void tick(uint8_t buttons = 0) {
    held = buttons;
    now += 25000;
    loop();
    expect(framebufferKept(), "drew past the end of the framebuffer");
}
static void press(uint8_t b) { tick(b); tick(0); }
static void ticks(int n, uint8_t b = 0) { while (n--) tick(b); }

// --- the pilot ------------------------------------------------------------------------------

// Turns onto the nearest enemy (or the balloon, when hurt) and fires when it is in line.
static uint8_t pilot() {
    const Player &p = game.player;
    Vec3 best = { 0, 0, 0 }; int32_t range = INT32_MAX; bool any = false;
    for (const Enemy &e : game.enemies) if (e.flying()) {
        const Vec3 s = p.see(e.at);
        int32_t d = distance(distance(s.x, s.z), s.y) + (s.z < 0 ? units(150) : 0);
        if (d < range) { range = d; best = s; any = true; }
    }
    if (game.balloon.there && p.hp <= 9) { best = p.see(game.balloon.at); any = true; }
    if (!any) return 0;
    uint8_t b = 0;
    // The seen place, with the bank taken out: which way to turn, and to climb.
    const int32_t s = sinA((uint16_t)p.roll), c = cosA((uint16_t)p.roll);
    const int32_t flat = (int32_t)(((int64_t)best.x * c + (int64_t)best.y * s) >> 14), up = (int32_t)(((int64_t)best.y * c - (int64_t)best.x * s) >> 14);
    const int32_t yaw = (int16_t)bearing(flat, best.z);
    if (yaw > deg(3) + p.roll / 6) b |= RIGHT_BUTTON; else if (yaw < -deg(3) + p.roll / 6) b |= LEFT_BUTTON;
    if (best.z > 0) { if (up > best.z / 24) b |= DOWN_BUTTON; else if (up < -best.z / 24) b |= UP_BUTTON; }
    if (best.z > units(120)) b |= A_BUTTON;
    if (best.z > 0 && best.z < units(270) && absOf(best.x) < units(7) + best.z / 25 && absOf(best.y) < units(7) + best.z / 25) b |= B_BUTTON;
    return b;
}

static void toTitle();

// Two quick taps of climb. True if it starts a loop.
static bool tapTwice(uint8_t climb = DOWN_BUTTON) {
    game.player.tapTimer = 0;
    tick(climb); tick(climb); ticks(3); tick(climb);
    return game.player.looping();
}

// Loops: the way round, both views, too high, from low down, and being shot down in one.
static void testLoops() {

    Player &p = game.player;
    const auto alone = [&] { for (Enemy &e : game.enemies) e.wait(60000); game.balloon.there = false; game.balloon.timer = 60000; p.hp = 15; };
    const auto level = [&](int height) { alone(); p.pitch = 0; p.roll = 0; p.loopLeft = 0; p.speed = Constants::Cruise_Speed; ticks(20); p.at.y = units(height); p.pitch = 0; };

    for (int view = 0; view < 2; view++) {
        cookie.chase = view;
        level(60);
        const uint16_t yaw = p.yaw; const int32_t from = p.at.y; int32_t top = 0; int n = 0; bool over = false;
        expect(tapTwice(), "two taps loop");
        for (; p.looping(); n++) {
            if (n % 20 == 0) shot(std::string(view ? "18_Loop_Chase_" : "18_Loop_Cockpit_") + std::to_string(100 + n));
            tick(n > 30 && n < 60 ? LEFT_BUTTON : 0);
            top = max(top, p.at.y); over |= p.facing.up.y < -16000;
        }
        printf("loop: %d ticks, up %ld units, ends %ld from where it began\n", n, (long)(top - from) / 256, (long)(p.at.y - from) / 256);
        expect(over, "goes over upside down"); expect(p.yaw == yaw && p.pitch == 0 && p.roll == 0, "comes out level, the same way");
        expect(absOf(p.at.y - from) < units(8), "comes out as high as it went in");
        expect(n > 140 && n < 175, "4 seconds");
        ticks(40); expect(!p.looping() && p.facing.up.y > 16000, "flies on");
    }

    level(116); expect(tapTwice(), "just room"); while (p.looping()) { tick(); expect(p.at.y <= Constants::Altitude_Max + units(6), "stays in the sky"); }
    level(125); expect(!tapTwice(), "no room"); expect(p.tooHigh, "and it says so"); shot("19_Too_High");
    level(14); expect(tapTwice(), "from low down"); while (p.looping()) { tick(); expect(p.at.y >= Constants::Altitude_Min, "the ground is not hit"); }

    level(60); tick(DOWN_BUTTON); ticks(14); tick(DOWN_BUTTON); expect(!p.looping(), "slow taps only climb");
    level(60); ticks(30, DOWN_BUTTON); tick(); tick(DOWN_BUTTON); expect(!p.looping(), "nor after a long climb");
    level(60); expect(!tapTwice(UP_BUTTON), "nor dives");
    cookie.upClimbs = 1; level(60); expect(tapTwice(UP_BUTTON), "with the stick the other way"); while (p.looping()) tick(); cookie.upClimbs = 0;
    level(60); ticks(20, RIGHT_BUTTON); expect(tapTwice(), "out of a turn"); while (p.looping()) tick(RIGHT_BUTTON); expect(p.roll == 0, "wings level");

    // Shot down at every stage of one.
    for (int at = 2; at < 160; at += 12) {
        cookie.chase = (at / 12) & 1;
        level(70); tapTwice(); ticks(at); p.hp = 0; tick();
        int32_t was = p.pitch;
        for (int n = 0; game.state == GameState::Dying; n++) { tick(); expect(absOf((int32_t)(int16_t)(p.pitch - was)) < deg(6), "falls without a jump"); was = p.pitch; expect(n < 1200, "reaches the ground"); }
        toTitle(); ticks(60); press(A_BUTTON); expect(game.state == GameState::Playing, "again");
    }

    // An enemy close behind: does it fly past?
    int past = 0, tried = 0;
    for (int n = 0; n < 40; n++) {
        level(70);
        Enemy &e = game.enemies[0]; e.spawn(p, 0, Paint::Scout);
        const Vec3 back = p.facing.toWorld({ units(n % 9 - 4), units(n % 5 - 2), -units(40 + n) });
        e.at = { p.at.x + back.x, p.at.y + back.y, p.at.z + back.z }; e.yaw = p.yaw; e.speed = Constants::Enemy_Speed_Behind; e.face();
        tapTwice(); while (p.looping()) { p.hp = 15; tick(); }
        tried++; if (p.see(e.at).z > 0) past++;
    }
    printf("enemies close behind that ended up in front: %d of %d\n", past, tried);
    expect(past * 4 > tried * 3, "a loop shakes them off");

}

static void toTitle() { while (game.state != GameState::Title) { press(A_BUTTON); ticks(20); } }

static void check() {
    const Player &p = game.player;
    expect(p.hp <= Constants::Player_HP, "health");
    expect(p.at.y >= units(2) - 256 && p.at.y <= Constants::Altitude_Max + units(game.state == GameState::Playing ? 20 : 60), "the player's height: " + std::to_string(p.at.y / 256) + " in state " + std::to_string((int)game.state));
    for (const Enemy &e : game.enemies) if (e.visible()) {
        expect(e.at.y > -units(4) && e.at.y < units(260), "an enemy's height");
        expect(absOf((int32_t)e.pitch) <= deg(70), "an enemy's pitch");
    }
}

// The splash, the menu, the controls, both views and the plane in every attitude.
static void testScreens() {

    ticks(12); shot("01_Splash");
    ticks(20); press(A_BUTTON);
    expect(game.state == GameState::Title, "the splash can be left");
    ticks(22); shot("02_Title_Drop");
    ticks(22); shot("02_Title_Cart");                       // the last tick before the menu: docs/cart.png
    ticks(38); shot("02_Title");
    ticks(45); shot("02_Title_2");
    ticks(400);

    // The menu: UP climbs or dives, the sound; both are kept.
    press(DOWN_BUTTON); press(A_BUTTON); expect(cookie.upClimbs == 1, "the stick"); press(A_BUTTON); expect(cookie.upClimbs == 0, "the stick back");
    press(DOWN_BUTTON); press(A_BUTTON); expect(cookie.sound == 0, "the sound"); shot("03_Menu"); press(A_BUTTON);
    { Cookie c; c.load(); expect(c.sound == 1 && c.upClimbs == 0, "saved"); }
    press(DOWN_BUTTON); press(A_BUTTON);
    expect(game.state == GameState::Playing, "take off");

    // Flying: which way each button goes, and that the turn comes from the bank.
    ticks(30); shot("10_Level");
    const uint16_t yaw0 = game.player.yaw;
    ticks(30, RIGHT_BUTTON); shot("11_Bank_Right");
    expect(game.player.roll > deg(45) && (int16_t)(game.player.yaw - yaw0) > deg(15), "a right turn");
    ticks(60); expect(absOf((int32_t)game.player.roll) < deg(3), "levels itself");
    ticks(30, LEFT_BUTTON | A_BUTTON); shot("12_Bank_Left"); expect(game.player.roll < -deg(45), "a left turn");
    ticks(40);
    const int32_t y0 = game.player.at.y;
    ticks(25, DOWN_BUTTON); shot("13_Climb"); expect(game.player.at.y > y0, "pulling back climbs");
    ticks(60); ticks(400, UP_BUTTON); shot("14_Low"); expect(game.player.at.y >= Constants::Altitude_Min, "the ground is not hit");
    ticks(120, DOWN_BUTTON);
    press(START_BUTTON); expect(game.state == GameState::Paused, "pause"); ticks(3); shot("15_Paused"); press(START_BUTTON); expect(game.state == GameState::Playing, "carries on");
    press(SELECT_BUTTON); expect(cookie.chase == 1, "the other view"); ticks(20); shot("16_Chase"); ticks(24, RIGHT_BUTTON); shot("17_Chase_Bank"); press(SELECT_BUTTON);

    // An enemy's turn, seen from beside and behind: the plane in every attitude.
    {
        Camera c; c.at = { 0, units(90), 0 }; c.facing.set(0, 0, 0); c.centreX = 64; c.centreY = 64; c.height = 128;
        for (int sheet = 0; sheet < 3; sheet++) {
            gfx_clear(Colour::Sky);
            for (int i = 0; i < 9; i++) {
                Facing f; 
                if (sheet == 0) f.set((uint16_t)(i * 65536 / 9), 0, 0);                       // turning on the spot
                if (sheet == 1) f.set(deg(20), deg(5), (int16_t)((i - 4) * deg(20)));         // rolling, going away
                if (sheet == 2) f.set(deg(200), -deg(5), (int16_t)((i - 4) * deg(20)));       // rolling, coming
                drawPlane(c, { units((i % 3 - 1) * 12), units(90 + (1 - i / 3) * 12), units(34) }, f, (Paint)(sheet + 1), i * 5000);
            }
            memcpy(glass, gfx_fb, sizeof glass); shot("20_Plane_" + std::to_string(sheet));
        }
    }

    testLoops();
    ticks(40 * 60, 0); expect(game.state != GameState::Splash, "still going");

}

// Whole games. Each part has its own seed; the first two save pictures.
static void testGames(int part) {

    const bool shots = part < 2;
    ticks(24 + part * 7); press(A_BUTTON); ticks(60); press(A_BUTTON);
    seedRandom(77 + part * 1009);
    expect(game.state == GameState::Playing, "take off");

    std::map<std::string, int> seen;
    std::map<std::string, uint32_t> last;       // pictures of the same thing are 5 seconds apart
    auto once = [&](const std::string &name, bool when, int upTo = 1) { if (shots && when && seen[name] < upTo && (!last[name] || chgame.frameCount - last[name] > 200)) { last[name] = chgame.frameCount; seen[name]++; shot("30_" + name + "_" + std::to_string(seen[name])); } };
    long total = 0; int best = 0;
    long passes = 0, turnedAt = 0;              // how far an enemy flies on past the player before it has turned back
    bool passed[Constants::Enemy_Count] = {};
    constexpr int Games = 12;
    for (int n = 0; n < Games; n++) {
        if (n) { toTitle(); press(A_BUTTON); }
        cookie.chase = (n + part) & 1;
        const uint32_t from = chgame.frameCount;
        int hurts = 0, hp = 15, behind = 0, evades = 0, loops = 0;
        while (game.state != GameState::GameOver) {
            // Its climbing is all quick taps, so it loops only when it means to: sometimes, when shot from behind.
            game.player.tapTimer = 0;
            if (game.state == GameState::Playing && game.behindYou == 50 && (n & 1)) { tapTwice(); loops += game.player.looping(); }
            tick(game.state == GameState::Playing ? pilot() : 0);
            check();
            const std::string v = cookie.chase ? "Chase_" : "Cockpit_";
            if (game.player.hp < hp) { hurts++; if (game.behindYou) behind++; }
            hp = game.player.hp;
            for (int i = 0; i < Constants::Enemy_Count; i++) {
                const Enemy &e = game.enemies[i];
                const int32_t x = game.player.at.x - e.at.x, z = game.player.at.z - e.at.z, range = distance(x, z);
                const int32_t off = absOf((int32_t)(int16_t)(bearing(x, z) - e.yaw));
                if (!e.flying()) passed[i] = false;
                else if (range < units(50) && off > deg(100)) passed[i] = true;
                else if (passed[i] && off < deg(60)) { passed[i] = false; passes++; turnedAt += range / 256; }
            }
            int near = INT32_MAX;
            for (const Enemy &e : game.enemies) if (e.flying()) {
                const Vec3 s = game.player.see(e.at);
                if (s.z > units(18) && s.z < units(60) && absOf(s.x) < s.z / 3 && absOf(s.y) < s.z / 4) { once(v + "Near", true, 3); if (absOf((int32_t)e.roll) > deg(40)) once(v + "Near_Banked", true, 4); if (e.paint == Paint::Ace) once(v + "Ace", true, 3); }
                if (e.state == Enemy::State::Evade) evades++;
            }
            once(v + "Firing", game.player.flash, 2);
            once(v + "Hurt", game.hurtFlash == 3, 1);
            once(v + "Down", game.gained && game.hitTimer == 50, 3);
            once(v + "Falling", game.state == GameState::Dying && game.ticks == 25);
            once(v + "Balloon", game.balloon.there && [&] { const Vec3 s = game.player.see(game.balloon.at); return s.z > units(25) && s.z < units(80) && absOf(s.x) < s.z / 3 && absOf(s.y) < s.z / 4; }(), 2);
            expect(chgame.frameCount - from < 40 * 60 * 30, "a game that never ends");
        }
        const int secs = (chgame.frameCount - from) / 40;
        printf("game %d.%02d: score %3d, kills %3d, %3d s, hit %2d times (%d from behind), evading %d s, %d loops\n", part, n + 1, game.player.score, game.player.kills, secs, hurts, behind, evades / 40, loops);
        total += game.player.score; best = max(best, (int)game.player.score);
        ticks(70); if (shots && !n) shot("40_GameOver_Letters_" + std::to_string(part));
        ticks(150); if (shots && !n) shot("40_GameOver_" + std::to_string(part));
        expect(cookie.best == best, "the best score is kept");
    }
    printf("part %d, %d games: %ld points on average, best %d; enemies turn back %ld units past (%ld times)\n", part, Games, total / Games, best, turnedAt / max(passes, 1L), passes);
    expect(total > Games, "the pilot can score");
    if (shots) { toTitle(); ticks(80); shot("50_Title_Best"); }

}

int main(int argc, char **argv) {

    framebufferGuard();
    setvbuf(stdout, nullptr, _IOLBF, 0);
    chgame.lockstep = -1;               // the simulator build starts paused
    setup();
    if (argc > 1 && !strcmp(argv[1], "games")) testGames(atoi(argv[2]));
    else testScreens();
    printf("passed\n");
    return 0;

}
