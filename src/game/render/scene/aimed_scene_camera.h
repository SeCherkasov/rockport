#pragma once

namespace nfs::render {
struct SceneView;
struct AimedSceneCameraArguments;
struct AimedSceneEnvironment;
struct AimedTargetScratch;
// Selects a scene target, builds its look-at frame and publishes camera settings.
class AimedSceneCamera final {
  public:
    static void Update(SceneView& view, int index);
#if defined(__x86_64__)
    static void Update(SceneView& view, int index, AimedSceneEnvironment&, AimedTargetScratch&);
#endif
  private:
    friend struct AimedSceneCameraEntries;
    static void UpdateArguments(AimedSceneCameraArguments& arguments);
};
} // namespace nfs::render
