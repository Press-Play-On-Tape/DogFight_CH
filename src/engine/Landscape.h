#pragma once

#include "Camera.h"

// The sky, the horizon and the ground (art/Ground.png, for ever in every
// direction), at any height and tilt. It fills the camera's rows, following the
// last frame down the screen as it is sent.
void drawLandscape(const Camera &camera);
