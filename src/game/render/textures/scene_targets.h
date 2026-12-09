#pragma once

namespace nfs::render {

// Creates the full-size scene target and the optional small auxiliary target.
class SceneTargets final {
public:
    static unsigned Create();

private:
    static void CreateColour();
    static void CreateDepth();
    static unsigned CreateAuxiliary();
};

}  // namespace nfs::render
