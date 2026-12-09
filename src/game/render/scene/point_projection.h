#pragma once
namespace nfs::render {
struct SceneView;
int ScenePointVisible(const SceneView& view, const float* point);
void ProjectScenePoint(const SceneView& view, float* output, const float* point,
                       int width, int height);
}
