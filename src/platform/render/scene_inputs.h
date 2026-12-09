#pragma once

#include <array>

namespace nfs::platform::render {

// Draw-context matrices are independent of any graphics API transform slots.
enum class SceneMatrix { World, View, Projection, Texture };
using SceneTransform = std::array<float, 16>;
using SceneColour = std::array<float, 4>;
using SceneVector = std::array<float, 3>;

struct SurfaceLighting {
    SceneColour diffuse{1, 1, 1, 1};
    SceneColour ambient{}, specular{}, emissive{};
    float power = 0;
};

enum class LightKind { None, Directional, Point, Spot };
struct SceneLight {
    LightKind kind = LightKind::None;
    SceneVector direction{}, position{};
    SceneColour diffuse{}, specular{}, ambient{};
    float range = 0, falloff = 0;
    SceneVector attenuation{};
    float innerAngle = 0, outerAngle = 0;
};

} // namespace nfs::platform::render
