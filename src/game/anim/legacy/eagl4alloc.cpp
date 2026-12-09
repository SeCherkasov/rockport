#include "core/hook.h"
#include "core/original.h"
#include "game/anim/original_data/objects.h"

// The two allocator relays of the EAGL4 animation library: bare jumps
// through the function pointers kept at 0x009117DC (allocate) and
// 0x009117E0 (free), which the setters 0x00491330 and 0x00491340
// (AnimationMemory setters) install. The callback arity belongs to the
// installed provider; these physical relays intentionally do not declare it.
//
// `jmp [ptr]` leaves the caller's stack words and the answer to the
// installed function, so its arity does not enter.

namespace nfs::anim {
// 0x00491350, 6 bytes. `jmp [0x009117DC]`. Cdecl, the stack is the
// allocator's.
__attribute__((naked)) void Allocate_491350() {
    // A C++ call can acquire a realignment frame and lose the caller's
    // arguments. Forward the untouched stack and return register directly.
    __asm__ volatile("jmp *" NFS_ASM_AT(bss_009117DC, +0x0, 0x009117dc));
    __builtin_unreachable();
}

// 0x00491360, 6 bytes. `jmp [0x009117E0]`. Cdecl, the stack is the free's.
__attribute__((naked)) void Free_491360() {
    __asm__ volatile("jmp *" NFS_ASM_AT(bss_009117E0, +0x0, 0x009117e0));
    __builtin_unreachable();
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x00491350, nfs::anim::Allocate_491350);
NFS_DIAGNOSTIC_CODE(0x00491350, nfs::anim::Allocate_491350);
NFS_BIND_CODE(0x00491360, nfs::anim::Free_491360);
NFS_DIAGNOSTIC_CODE(0x00491360, nfs::anim::Free_491360);
