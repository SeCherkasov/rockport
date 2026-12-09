#pragma once

namespace nfs::sim::detail {

// The two native lists have different maximum element counts.
unsigned GrowTaskList(volatile unsigned* size, unsigned count, unsigned limit);

}  // namespace nfs::sim::detail
