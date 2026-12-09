#pragma once

namespace nfs::render {
// Runs one display frame, including pending changes and final presentation.
class FrameRenderer final {
public:
    static void RenderFrame();
private:
    static void HandlePendingChanges();
    static void UpdateFrontendLayout();
    static void PrepareViews();
    static void ConfigureDepthOfField();
    static void RenderScene();
    static void PresentFrame();
    static unsigned layoutWidth_;
    static unsigned layoutHeight_;
};
}  // namespace nfs::render
