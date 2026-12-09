#include "core/hook.h"
#include "core/original.h"

// Relays of zPhysics.obj and zPhysicsBehaviors.obj into the table of a
// member. Each ends in a bare `jmp [eax+K]` with the member in ecx; the
// caller's stack words and the answer are left to the slot, so the slot's
// arity does not enter.

namespace nfs::car {

// 0x0066B3A0, 15 bytes. Slot 0x04 of the object embedded at +0xB0; entry
// 24 of the table 0x008A9CB8 (car/physicshelpers.cpp). Thiscall, the stack
// is the slot's.
__attribute__((naked)) void NFS_THISCALL EmbeddedSlot4_66b3a0(void*) {
    // Preserve the slot's unknown stack arguments and return convention.
    __asm__ volatile("add $0xb0,%ecx\n\tmov (%ecx),%eax\n\tjmp *0x4(%eax)");
    __builtin_unreachable();
}

// 0x0066B450, 8 bytes. Slot 0x1C of the object held at +0x18. The
// avoidable bounds query forwards its two output pointers through here.
// Thiscall, the stack is the slot's.
__attribute__((naked)) void NFS_THISCALL HeldSlot1c_66b450(void*) {
    __asm__ volatile("mov 0x18(%ecx),%ecx\n\tmov (%ecx),%eax\n\tjmp *0x1c(%eax)");
    __builtin_unreachable();
}

// 0x0068CED0, 9 bytes. Slot 0x04 of the object embedded at +0x48; entry 4
// of the table 0x008AB590 and entry 21 of 0x008AB610 (zPhysicsBehaviors).
// Thiscall, the stack is the slot's.
__attribute__((naked)) void NFS_THISCALL EmbeddedSlot4_68ced0(void*) {
    __asm__ volatile("add $0x48,%ecx\n\tmov (%ecx),%eax\n\tjmp *0x4(%eax)");
    __builtin_unreachable();
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0066b3a0, nfs::car::EmbeddedSlot4_66b3a0);
NFS_DIAGNOSTIC_CODE(0x0066b3a0, nfs::car::EmbeddedSlot4_66b3a0);
NFS_BIND_CODE(0x0066b450, nfs::car::HeldSlot1c_66b450);
NFS_DIAGNOSTIC_CODE(0x0066b450, nfs::car::HeldSlot1c_66b450);
NFS_BIND_CODE(0x0068ced0, nfs::car::EmbeddedSlot4_68ced0);
NFS_DIAGNOSTIC_CODE(0x0068ced0, nfs::car::EmbeddedSlot4_68ced0);
