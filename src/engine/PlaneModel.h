#pragma once

#include "Camera.h"

// Whose paint a plane wears: the rows of art/Paint.png.
enum class Paint : uint8_t { Player, Scout, Veteran, Ace };

// Draws a biplane in 3D. `propeller` is how far round its propeller is.
void drawPlane(const Camera &camera, const Vec3 &place, const Facing &facing, Paint paint, uint16_t propeller);
