#include "PlaneModel.h"

#include <CHGame.h>
#include "../images/Sprites.h"
#include "../utils/Palettes.h"

// -----------------------------------------------------------------------------
//  The biplane. Its corners are in sixteenths of a unit: x to its right, y up,
//  z towards its nose. The wings are ten units across.
//
//  There is no depth buffer and nothing is sorted: a biplane is simple enough to
//  know what is in front. From above, the bottom wing is drawn first and the top
//  wing last, from below the other way round, and the tail before or after the
//  rest of it, depending on which end is nearer.
// -----------------------------------------------------------------------------

namespace {

    enum Corner : uint8_t {
        Nose_BL, Nose_BR, Nose_TR, Nose_TL,                     // the front of the engine
        Body_BL, Body_BR, Body_TR, Body_TL,                     // behind the pilot
        Tail_B, Tail_T,                                         // the body's end
        Top_FL, Top_FC, Top_FR, Top_BR, Top_BC, Top_BL,         // the top wing
        Low_FL, Low_FC, Low_FR, Low_BR, Low_BC, Low_BL,         // the bottom wing
        Plane_FL, Plane_FR, Plane_BR, Plane_BL,                 // the tailplane
        Fin_F, Fin_T, Fin_B, Fin_L,                             // the fin
        Strut_LT, Strut_LB, Strut_RT, Strut_RB,
        Wheel_L, Wheel_R,
        Mark_L0, Mark_L1, Mark_L2, Mark_L3, Mark_R0, Mark_R1, Mark_R2, Mark_R3,
        Head_B, Head_T,
        Hub, Corners
    };

    const int8_t CORNERS[Corners][3] = {
        { -9, -9, 36 }, { 9, -9, 36 }, { 9, 9, 36 }, { -9, 9, 36 },
        { -9, -10, -6 }, { 9, -10, -6 }, { 9, 9, -6 }, { -9, 9, -6 },
        { 0, -3, -64 }, { 0, 5, -64 },
        { -80, 28, 22 }, { 0, 25, 24 }, { 80, 28, 22 }, { 80, 28, -5 }, { 0, 25, -6 }, { -80, 28, -5 },
        { -70, -6, 14 }, { 0, -10, 16 }, { 70, -6, 14 }, { 70, -6, -10 }, { 0, -10, -11 }, { -70, -6, -10 },
        { -28, 4, -46 }, { 28, 4, -46 }, { 28, 4, -65 }, { -28, 4, -65 },
        { 0, 5, -44 }, { 0, 24, -58 }, { 0, 24, -70 }, { 0, -2, -68 },
        { -55, 27, 10 }, { -55, -7, 4 }, { 55, 27, 10 }, { 55, -7, 4 },
        { -15, -24, 20 }, { 15, -24, 20 },
        { -66, 28, 17 }, { -48, 28, 17 }, { -48, 27, 0 }, { -66, 27, 0 },
        { 48, 28, 17 }, { 66, 28, 17 }, { 66, 27, 0 }, { 48, 27, 0 },
        { 0, 9, -10 }, { 0, 17, -9 },
        { 0, 0, 40 },
    };

    // The columns of art/Paint.png.
    enum Part : uint8_t { Body = 0, Wings = 3, Tail = 6, Nose = 9, Mark = 12, Struts = 13 };

    constexpr int16_t Blade = 28;                               // the propeller's, in sixteenths
    constexpr int32_t Nearest = 192;                            // Q8: a corner nearer than this is not drawn

    struct Point { int16_t x, y; };                             // on the screen, in sixteenths of a pixel

    Point points[Corners + 2];
    bool ahead[Corners + 2];
    const uint8_t *paint;

    void polygon(const uint8_t *corners, uint8_t n, uint8_t colour) {

        int16_t xy[8];

        for (uint8_t i = 0; i < n; i++) {
            if (!ahead[corners[i]]) return;
            xy[i * 2] = points[corners[i]].x;
            xy[i * 2 + 1] = points[corners[i]].y;
        }

        fillConvex(xy, n, colour);

    }

    // Only if it faces us: its corners go clockwise, seen from outside.
    void side(uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint8_t colour) {

        const Point &p = points[a], &q = points[b], &r = points[c];
        const int32_t turn = (int32_t)(q.x - p.x) * (r.y - p.y) - (int32_t)(q.y - p.y) * (r.x - p.x);
        if (turn <= 0) return;

        const uint8_t corners[4] = { a, b, c, d };
        polygon(corners, 4, colour);

    }

    void quad(uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint8_t colour) {

        const uint8_t corners[4] = { a, b, c, d };
        polygon(corners, 4, colour);

    }

    void line(uint8_t a, uint8_t b, uint8_t colour) {

        if (!ahead[a] || !ahead[b]) return;

        const int16_t x0 = points[a].x >> 4, y0 = points[a].y >> 4, x1 = points[b].x >> 4, y1 = points[b].y >> 4;
        if ((x0 < 0 && x1 < 0) || (y0 < 0 && y1 < 0) || (x0 >= GFX_W && x1 >= GFX_W) || (y0 >= GFX_H && y1 >= GFX_H)) return;

        gfx_line(x0, y0, x1, y1, colour);

    }

    // In shadow, in half light or in full light, for how squarely it faces the sun (Q14).
    uint8_t lit(uint8_t part, int32_t sun) { return paint[part + (sun > 8600 ? 2 : sun > 0 ? 1 : 0)]; }

    int32_t towardsSun(const Vec3 &v) { return (v.x * 6500 + v.y * 13500 + v.z * 6500) >> 14; }

}


void drawPlane(const Camera &camera, const Vec3 &place, const Facing &facing, Paint whose, uint16_t propeller) {

    Vec3 centre;
    if (!camera.see(place, centre) || centre.z < units(3)) return;

    // All of it off the screen?

    const int32_t reach = units(7);
    if (absOf(centre.x) - reach > centre.z * 3 / 4 + reach || absOf(centre.y) - reach > centre.z * 3 / 4 + reach) return;

    paint = Images::Paint[(uint8_t)whose];

    // Very far away: a speck, with a hint of wings.

    if (centre.z > units(420)) {
        const Vec3 wing = camera.facing.see(facing.right);
        const int32_t x = camera.screenX(centre), y = camera.screenY(centre);
        gfx_line(x - (wing.x >> 13), y + (wing.y >> 13), x + (wing.x >> 13), y - (wing.y >> 13), Colour::Gunmetal);
        return;
    }

    // The plane's axes, as the camera sees them.

    const Vec3 r = camera.facing.see(facing.right), u = camera.facing.see(facing.up), f = camera.facing.see(facing.fwd);

    const int16_t bladeX = (int16_t)((cosA(propeller) * Blade) >> 14), bladeY = (int16_t)((sinA(propeller) * Blade) >> 14);

    for (uint8_t i = 0; i < Corners + 2; i++) {

        int32_t x, y, z;

        if (i < Corners)        { x = CORNERS[i][0]; y = CORNERS[i][1]; z = CORNERS[i][2]; }
        else if (i == Corners)  { x = bladeX; y = bladeY; z = CORNERS[Hub][2]; }
        else                    { x = -bladeX; y = -bladeY; z = CORNERS[Hub][2]; }

        const int32_t seenZ = centre.z + ((x * r.z + y * u.z + z * f.z) >> 10);
        ahead[i] = seenZ >= Nearest;
        if (!ahead[i]) continue;

        const int32_t seenX = centre.x + ((x * r.x + y * u.x + z * f.x) >> 10);
        const int32_t seenY = centre.y + ((x * r.y + y * u.y + z * f.y) >> 10);

        constexpr int32_t Edge = 16000;                         // a thousand pixels: fillConvex() can take no more
        points[i].x = (int16_t)clampTo<int32_t>(camera.centreX * 16 + seenX * (Camera::Focal * 16) / seenZ, -Edge, Edge);
        points[i].y = (int16_t)clampTo<int32_t>(camera.centreY * 16 - seenY * (Camera::Focal * 16) / seenZ, -Edge, Edge);

    }

    // Where the camera is, as the plane sees it: is it above, below, behind?

    const Vec3 c = { centre.x >> 2, centre.y >> 2, centre.z >> 2 };
    const int32_t height = -((c.x * u.x + c.y * u.y + c.z * u.z) >> 14);
    const int32_t before = -((c.x * f.x + c.y * f.y + c.z * f.z) >> 14);
    const bool above = height > 32;
    const bool behind = before < 0;
    const bool close = centre.z < units(75);

    const int32_t sunUp = towardsSun(facing.up), sunRight = towardsSun(facing.right), sunFwd = towardsSun(facing.fwd);
    const int32_t sunFlat = above ? sunUp : -sunUp;             // on the side of the wings that shows

    auto tail = [&]() {

        const uint8_t flat = lit(Tail, sunFlat);
        const uint8_t onLeft = lit(Body, -sunRight), onRight = lit(Body, sunRight);

        if (!above) {
            quad(Fin_F, Fin_T, Fin_B, Fin_L, lit(Tail, absOf(sunRight)));
            quad(Plane_FL, Plane_FR, Plane_BR, Plane_BL, flat);
        }

        side(Body_TL, Tail_T, Tail_B, Body_BL, onLeft);
        side(Tail_T, Body_TR, Body_BR, Tail_B, onRight);

        const uint8_t top[3] = { Body_TL, Tail_T, Body_TR }, bottom[3] = { Body_BL, Tail_B, Body_BR };
        polygon(above ? top : bottom, 3, lit(Body, sunFlat));

        if (above) {
            quad(Plane_FL, Plane_FR, Plane_BR, Plane_BL, flat);
            quad(Fin_F, Fin_T, Fin_B, Fin_L, lit(Tail, absOf(sunRight)));
        }

        line(Plane_FL, Plane_FR, flat);
        line(Fin_L, Fin_T, lit(Tail, absOf(sunRight)));
        line(Body_TL, Tail_T, onLeft);

    };

    auto lowWing = [&]() {

        const uint8_t colour = lit(Wings, sunFlat);
        quad(Low_FL, Low_FC, Low_BC, Low_BL, colour);
        quad(Low_FC, Low_FR, Low_BR, Low_BC, colour);
        line(Low_FL, Low_FC, paint[Wings]);                     // however thin the wing looks, its edge shows
        line(Low_FC, Low_FR, paint[Wings]);

    };

    auto topWing = [&]() {

        const uint8_t colour = lit(Wings, sunFlat);
        quad(Top_FL, Top_FC, Top_BC, Top_BL, colour);
        quad(Top_FC, Top_FR, Top_BR, Top_BC, colour);

        if (above && close) {
            quad(Mark_L0, Mark_L1, Mark_L2, Mark_L3, paint[Mark]);
            quad(Mark_R0, Mark_R1, Mark_R2, Mark_R3, paint[Mark]);
        }

        line(Top_FL, Top_FC, paint[Wings]);
        line(Top_FC, Top_FR, paint[Wings]);
        if (close) {
            line(Top_BL, Top_BC, paint[Wings]);
            line(Top_BC, Top_BR, paint[Wings]);
        }

    };

    auto struts = [&]() {

        if (centre.z > units(140)) return;
        line(Strut_LT, Strut_LB, paint[Struts]);
        line(Strut_RT, Strut_RB, paint[Struts]);
        if (!close) return;
        line(Low_FL, Strut_LT, paint[Struts]);
        line(Low_FR, Strut_RT, paint[Struts]);
        line(Body_TL, Top_BC, paint[Struts]);
        line(Body_TR, Top_BC, paint[Struts]);

    };

    auto wheels = [&]() {

        if (!close || !ahead[Wheel_L] || !ahead[Wheel_R]) return;
        line(Nose_BL, Wheel_L, paint[Struts]);
        line(Nose_BR, Wheel_R, paint[Struts]);
        line(Wheel_L, Wheel_R, paint[Struts]);
        const int32_t size = Camera::Focal * units(5) / 16 / centre.z;
        gfx_fillCircle(points[Wheel_L].x >> 4, points[Wheel_L].y >> 4, size, Colour::Black);
        gfx_fillCircle(points[Wheel_R].x >> 4, points[Wheel_R].y >> 4, size, Colour::Black);

    };

    auto body = [&]() {

        side(Nose_TL, Body_TL, Body_BL, Nose_BL, lit(Body, -sunRight));
        side(Body_TR, Nose_TR, Nose_BR, Body_BR, lit(Body, sunRight));
        side(Nose_TL, Nose_TR, Body_TR, Body_TL, lit(Body, sunUp));
        side(Nose_BR, Nose_BL, Body_BL, Body_BR, lit(Body, -sunUp));
        side(Nose_TR, Nose_TL, Nose_BL, Nose_BR, lit(Nose, sunFwd));

        if (close && ahead[Head_T] && above) {                  // the pilot
            const int32_t size = Camera::Focal * units(4) / 16 / centre.z;
            gfx_fillCircle(points[Head_T].x >> 4, points[Head_T].y >> 4, size, Colour::Wood);
        }

    };

    auto prop = [&]() { if (centre.z < units(200)) line(Corners, Corners + 1, close ? Colour::Black : Colour::Gunmetal); };

    // From the furthest to the nearest.

    if (behind) prop(); else tail();

    if (above)  { wheels(); lowWing(); struts(); body(); topWing(); }
    else        { topWing(); struts(); body(); lowWing(); wheels(); }

    if (behind) tail(); else prop();

}
