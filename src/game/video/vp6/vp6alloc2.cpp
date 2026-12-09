#include "game/memory/release_transport.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// The release half of the VP6 library's allocation relay; the allocation
// half is Allocate_7fbb8f in video/vp6alloc.cpp (belongs next to it).

namespace nfs::video {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Slot 1 of the host allocator at 0x009C1948: thiscall, two words (the
// block and 0).
using HostFree7fbbc2Fn = int NFS_THISCALL(void* self, void* block,
                                          unsigned zero);

}  // namespace

// 0x007FBBC2, 31 bytes (ends at the tail jump 0x007FBBDC). With a host
// allocator installed its slot 1 takes the block and 0; otherwise the
// block goes to 0x007C7250 (a tail jump). eax is whatever the callee left,
// handed on. cdecl, bare `ret`.
int Free_7fbbc2(void* block) {
    void* const host = NFS_OBJ(bss_009C1948);
    if (host != nullptr) {
        HostFree7fbbc2Fn* const slot =
            (*static_cast<HostFree7fbbc2Fn***>(host))[1];
        return slot(host, block, 0u);
    }
    return __builtin_bit_cast(int, ::nfs::memory::runtime::ReleaseUnspecified(block));
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007fbbc2, nfs::video::Free_7fbbc2);
NFS_DIAGNOSTIC_CODE(0x007fbbc2, nfs::video::Free_7fbbc2);
