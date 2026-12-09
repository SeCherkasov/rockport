#pragma once
#include "game/camera/views/frame_publication.h"
#include <span>
namespace nfs::render {
struct SceneView;
struct EnvironmentMapContext {
    SceneView& primary;
    const float* up;
    float* publishedOrientation;
    const volatile unsigned& pace;
    const volatile unsigned& tick;
    const unsigned* divisors;
    const unsigned* patterns;
    const volatile unsigned& firstProjectionWord;
    const volatile unsigned& secondProjectionWord;
    const volatile unsigned short& projectionAngle;
    const volatile unsigned& placementStep;
    camera::FramePublicationEnvironment& publication;
};
// Focus is borrowed from the existing player/car selection service.
void PlaceEnvironmentMapCameras(const float* focus, const float* eyeOffset, EnvironmentMapContext&);
} // namespace nfs::render
