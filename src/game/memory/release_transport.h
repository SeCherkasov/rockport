#pragma once

namespace nfs::memory::runtime {

// Physical EAX transport for legacy callers that expose the void release's
// unspecified machine result. Retains the original EAX seed and two-word
// packet; this does not define a C++ release value.
unsigned ReleaseUnspecified(void* block);

}  // namespace nfs::memory::runtime
