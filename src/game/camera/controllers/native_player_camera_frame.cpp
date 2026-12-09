#include "game/camera/controllers/native_player_camera_frame.h"

#include <cstring>

#include "game/math/calculation.h"
#include "game/math/geometry/legacy_geometry.h"

namespace nfs::camera {
// 47EED0: identity precedes lookup, and the acquired body survives callbacks.
void CaptureNativePlayerCameraFrame(float* result, PlayerCameraFrameServices& source) {
    for (unsigned i = 0; i != 16; ++i) result[i] = i % 5 == 0 ? 1 : 0;
    if (source.PlayerCount() == 0) return;
    void* const player = source.Source();
    if (!player) return;
    void* const vehicle = source.Vehicle(player);
    void* const body = source.Body(vehicle);
    if (!body) return;
    float matrix[16];
    source.BodyMatrix(body, matrix);
    math::PermuteMatrixAxes(result, matrix);
    const float* const position = source.BodyPosition(body);
    const volatile math::Calculation negativeX = -math::Calculation(position[0]);
    unsigned rawZ;
    std::memcpy(&rawZ, position + 2, sizeof rawZ);
    const volatile math::Calculation y = position[1];
    std::memcpy(result + 12, &rawZ, sizeof rawZ);
    result[13] = static_cast<float>(negativeX);
    result[14] = static_cast<float>(y);
}
}  // namespace nfs::camera
