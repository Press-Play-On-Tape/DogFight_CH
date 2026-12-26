#pragma once

#include "../engine/Camera.h"

// The clouds: always the same ones, over and over in every direction.
namespace Clouds {

    constexpr uint8_t Count = 11;

    // Where a cloud is, the one of its repeats that is nearest the camera.
    Vec3 place(uint8_t index, const Camera &camera);
    void draw(uint8_t index, const Camera &camera, const Vec3 &place);

}
