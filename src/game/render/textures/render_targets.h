#pragma once

namespace nfs::render {

// Runs the target creation sequence shared by startup and device reset.
class RenderTargets final {
public:
    static void Create();
    static void RebuildBindings();

private:
    static void CaptureDefaultSurfaces();
};

}  // namespace nfs::render
