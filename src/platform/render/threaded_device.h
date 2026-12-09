#pragma once

#include "platform/render_gpu.h"

namespace nfs::platform::render::gpu {

// Single-producer device: CPU command production overlaps one backend worker.
// AllocationBytes returns the most recent completed backend snapshot. Resource
// destruction is queued after prior uses; the global drain completes those
// deletions before inspecting/checkpointing backend registries.
// Opt in only when identical sampler setters have no backend side effects.
std::unique_ptr<Device> CreateThreadedDevice(std::unique_ptr<Device> backend,
                                           bool suppressIdenticalSamplers = false);
void DrainThreadedDevices();

}  // namespace nfs::platform::render::gpu
