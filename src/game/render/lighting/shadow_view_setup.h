#pragma once

namespace nfs::render {
// Applies one shadow camera's angle and clipping settings before projection.
class ShadowViewSetup final {
public:
    static void Prepare(int index);
};
}  // namespace nfs::render
