#include "game/memory/runtime_memory.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::video {
void* Alloc_7fc5f5(unsigned size, unsigned flags);
}  // namespace nfs::video



// The VP6 library's allocation relay: the host allocator object at
// 0x009C1948 (installed by Store_7fbb7c in video/vp6.cpp) or the library's
// own heap. Belongs next to video/vp6.cpp, whose Alloc_7fc5f5 reaches it.

namespace nfs::video {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Slot 0 of the host allocator: thiscall, two words -- the size and a
// 12-byte request block the relay zeroes; returns the block.
using HostAllocFn = void* NFS_THISCALL(void* self, unsigned size,
                                       void* request);
// 0x007C66D0 -- the library heap, cdecl, one word, returns the block.
using HeapAllocFn = void*(unsigned size);

}  // namespace

// 0x007FBB8F, 51 bytes. With a host allocator at 0x009C1948 its slot 0 is
// called with `size` and a zeroed three-word request; otherwise 0x007C66D0.
// Both answers are returned. Cdecl, bare `ret`.
void* Allocate_7fbb8f(unsigned size) {
    void* const host = NFS_OBJ(bss_009C1948);
    if (host != nullptr) {
        unsigned request[3];
        request[0] = 0;
        request[1] = 0;
        request[2] = 0;
        HostAllocFn* const slot = (*static_cast<HostAllocFn***>(host))[0];
        return slot(host, size, request);
    }
    return ::nfs::memory::runtime::Allocate(size);
}

// 0x007FC60C, 50 bytes. The library's byte fill: `value`'s low byte spread
// over a dword, count/4 dwords (`rep stosd`) then count&3 bytes (`rep
// stosb`); answers `destination`. Cdecl, bare `ret`.
void* Fill_7fc60c(void* destination, int value, unsigned count) {
    const unsigned byte = static_cast<unsigned char>(value);
    const unsigned half = byte | (byte << 8);
    ::nfs::FillBlock(destination, half | (half << 16), count);
    return destination;
}

namespace {

// 0x007FC5F5 -- the library allocator, cdecl, two words (the second is
// dropped by it), returns the block.
using CountedAllocFn = void*(unsigned size, unsigned flags);
// 0x007FC60C -- the byte fill above, cdecl, three words.
using CountedFillFn = void*(void* destination, int value, unsigned count);

}  // namespace

// 0x007FC63E, 47 bytes. Allocates count*size bytes (0x007FC5F5 with
// `flags`) and, when that succeeded, zeroes them through 0x007FC60C;
// answers the block. Cdecl, bare `ret`.
void* AllocateZeroed_7fc63e(unsigned count, unsigned size, unsigned flags) {
    const unsigned bytes = count * size;
    void* const block =
        ::nfs::Named<CountedAllocFn>(&::nfs::video::Alloc_7fc5f5)(bytes, flags);
    if (block != nullptr) {
        ::nfs::Named<CountedFillFn>(&::nfs::video::Fill_7fc60c)(block, 0, bytes);
    }
    return block;
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007fbb8f, nfs::video::Allocate_7fbb8f);
NFS_DIAGNOSTIC_CODE(0x007fbb8f, nfs::video::Allocate_7fbb8f);
NFS_BIND_CODE(0x007fc60c, nfs::video::Fill_7fc60c);
NFS_DIAGNOSTIC_CODE(0x007fc60c, nfs::video::Fill_7fc60c);
NFS_BIND_CODE(0x007fc63e, nfs::video::AllocateZeroed_7fc63e);
NFS_DIAGNOSTIC_CODE(0x007fc63e, nfs::video::AllocateZeroed_7fc63e);
