#pragma once
#include "game/render/scene/view_projection.h"
#include "game/render/scene/aimed_scene_context.h"
#include "game/render/scene/environment_map_context.h"
#include <span>
namespace nfs::render {
struct EnvironmentProjectionPreparation {
    const volatile unsigned& enabled;
    const float* const& focus;
    const float* eyeOffset;
    EnvironmentMapContext& context;
};
// View ownership/layout and environment-camera lifecycle precede this numeric
// preparation pass. Each environment carries the actual target dimensions.
struct ProjectionPreparation {
    std::span<SceneView> views;
    std::span<const ProjectionEnvironment> environments;
    const volatile unsigned& rearNearWord;
    AimedSceneEnvironment& aimed;
    AimedTargetScratch& targetScratch;
    EnvironmentProjectionPreparation& environment;
};
void PrepareViewProjections(ProjectionPreparation&);
} // namespace nfs::render
