#include "game/audio/mixing/voice_mix_ring.h"
#if defined(__i386__)
#include "game/memory/allocation/network_heap.h"
#include "game/memory/allocation/heap.h"
namespace nfs::audio {
namespace {
void* Allocate(void*, unsigned bytes) { return memory::AllocateNetworkBlock(bytes); }
void Release(void*, void* block) { memory::HeapFree(block); }
}
VoiceMixRingServices OriginalVoiceMixRingServices() { return {nullptr, Allocate, Release}; }
}
#endif
