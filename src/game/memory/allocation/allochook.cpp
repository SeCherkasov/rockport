#include "game/anim/resources/animation_library_allocators.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Relays to the allocation hook kept at 0x008EE4D0 (cdecl: size, flags;
// callers clean both words, `add esp,0x8` at 0x004A232D, and
// car/createsingleton.cpp calls it with (4, 0)), with the flags forced to
// zero. The allocation twins of the free relays in memory/freehook.cpp
// (belongs next to it).

namespace nfs::memory {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using AllocHookFn = void*(unsigned size, unsigned flags);

}  // namespace

// 0x00445230 and 0x00445270, 14 bytes each, byte for byte the same. The
// second word is overwritten with 0 in place (`mov [esp+0x8],0`) and the
// stack goes on to the hook (`jmp [0x008EE4D0]`). The address is the
// template parameter only so that each copy is its own body. Cdecl, two
// words, the hook's own `ret`. No reference in the image.
template <unsigned Address>
void* AllocateFlat(unsigned size, unsigned) {
    return ::nfs::anim::ReadAnimationAllocator<AllocHookFn>()(size, 0u);
}

}  // namespace nfs::memory

NFS_BIND_CODE(0x00445230, nfs::memory::AllocateFlat<0x00445230u>);
NFS_DIAGNOSTIC_CODE(0x00445230, nfs::memory::AllocateFlat<0x00445230u>);
NFS_BIND_CODE(0x00445270, nfs::memory::AllocateFlat<0x00445270u>);
NFS_DIAGNOSTIC_CODE(0x00445270, nfs::memory::AllocateFlat<0x00445270u>);
