#include "game/render/postprocess/surface_filter_kernels.h"
#include <bit>
namespace nfs::render {
namespace {
constexpr float kOneThird = std::bit_cast<float>(0x3eaaaaabu);
constexpr float kOneSixth = std::bit_cast<float>(0x3e2aaaabu);
}  // namespace

constinit const FullscreenTap SurfaceFilterKernels::copy_{1.0f, 0.0f, 0.0f};
constinit const SurfaceFilterKernels::FourTaps SurfaceFilterKernels::verticalBlur_{
    {kOneThird, 0.0f, 1.5f}, {kOneSixth, 0.0f, 3.0f},
    {kOneThird, 0.0f, -1.5f}, {kOneSixth, 0.0f, -3.0f},
};
constinit const SurfaceFilterKernels::FourTaps SurfaceFilterKernels::horizontalBlur_{
    {kOneThird, 1.5f, 0.0f}, {kOneSixth, 3.0f, 0.0f},
    {kOneThird, -1.5f, 0.0f}, {kOneSixth, -3.0f, 0.0f},
};
constinit const SurfaceFilterKernels::FourTaps SurfaceFilterKernels::halfPixelGrid_{
    {0.25f, -0.5f, -0.5f}, {0.25f, 0.5f, -0.5f},
    {0.25f, -0.5f, 0.5f}, {0.25f, 0.5f, 0.5f},
};
constinit const FullscreenTap SurfaceFilterKernels::quarterWeight_{0.25f, 0.0f, 0.0f};

} // namespace nfs::render
