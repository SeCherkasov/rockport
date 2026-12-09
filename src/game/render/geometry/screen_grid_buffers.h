#pragma once

namespace nfs::render {

// Shared ten-by-ten patch used by screen-space deformation passes.
class ScreenGridBuffers final {
public:
    static long Create();

private:
    static void FillIndices(unsigned short* destination);
};

}  // namespace nfs::render
