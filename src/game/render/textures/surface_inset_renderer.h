#pragma once

namespace nfs::render {

class SurfaceInsetRenderer final {
public:
    static void Render();

private:
    struct Workspace;
    static void PrepareView(Workspace& work);
    static void ResetMatrices(Workspace& work);
    static void SetCorners(Workspace& work, unsigned left, unsigned right);
    static void* SelectTexture();
    static void Draw(void* texture, Workspace& work);
};

}  // namespace nfs::render
