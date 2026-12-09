#pragma once

namespace nfs::audio {

// Keep the existing audio pool selection and allocation diagnostics.
void* AllocateSoundHeap(int size, unsigned flags);

}  // namespace nfs::audio
