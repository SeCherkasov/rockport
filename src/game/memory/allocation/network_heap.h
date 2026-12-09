#pragma once

namespace nfs::memory {

// Counts every request, including failures. Large signed sizes use pool 0;
// sizes up to and including 256000 use pool 8.
void* AllocateNetworkBlock(unsigned size) __attribute__((force_align_arg_pointer));

}  // namespace nfs::memory
