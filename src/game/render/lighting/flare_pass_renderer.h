#pragma once

namespace nfs::render {

// Renders scene flares into their effect target and restores the main target.
class FlarePassRenderer final {
public:
    static void Render();

private:
    static void PrepareTarget(unsigned& material, int& token);
    static void DrawContents(unsigned& material);
    static void RestoreTargets(int& token);
};

}  // namespace nfs::render
