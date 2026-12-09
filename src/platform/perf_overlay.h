#pragma once

#include "platform/render_gpu.h"
#include <span>
#include <vector>

namespace nfs::platform::perf {
struct AllocationStats {
    bool available = false;
    std::uint64_t images = 0, buffers = 0;
};
struct Panel {
    render::gpu::Rect background{};
    std::vector<render::gpu::Rect> pixels;
};
// Called once per displayed frame; expensive process/driver queries run at 1 Hz.
const Panel& Frame(unsigned width, unsigned height, AllocationStats allocations = {});
}
