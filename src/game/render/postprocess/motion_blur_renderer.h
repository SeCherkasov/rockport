#pragma once

namespace nfs::render {

class MotionBlurRenderer final {
public:
    static void Render();

private:
    struct Workspace;
    static void* UpdateStrength();
    static void BuildCorners(Workspace& work, void* scene);
    static bool ResolveLevel(Workspace& work);
    static void FilterScene(Workspace& work);
    static void Compose(Workspace& work);
};

}  // namespace nfs::render
