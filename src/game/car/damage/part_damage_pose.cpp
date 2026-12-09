#include "game/car/damage/vehiclepartdamagebehaviour.h"

#include "core/hook.h"
#include "core/opaque.h"

namespace nfs::math { void CopyMatrix4x4_444fe0(void*, const void*); }

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));

// CopyMatrix's accepted void API does not express the native physical EAX.
// Its native caller seeds EAX with destination and forwards the last reply.
unsigned CopyReply(void*, const void*) __attribute__((naked, noipa));
unsigned CopyReply(void*, const void*) {
    asm volatile("push %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
                 "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
                 "and $-16,%%esp\n\tsub $16,%%esp\n\t"
                 "mov 12(%%ebp),%%edx\n\tmov %%edx,4(%%esp)\n\t"
                 "mov 8(%%ebp),%%eax\n\tmov %%eax,(%%esp)\n\t"
                 "call %P[copy]\n\tmov %%ebp,%%esp\n\tpop %%ebp\n\t"
                 ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [copy] "i"(&math::CopyMatrix4x4_444fe0) : "memory");
}
}  // namespace

unsigned VehiclePartDamageBehaviour::Pose(const void* matrix) {
    const void* const heldMatrix = Opaque(matrix);
    unsigned cell = reinterpret_cast<unsigned>(&firstPartRecord);
    unsigned reply = 0;
    for (unsigned left = 23; left != 0; --left, cell += 4) {
        const unsigned record = *reinterpret_cast<const volatile Word*>(cell);
        reply = CopyReply(reinterpret_cast<void*>(record + 0x20u), heldMatrix);
    }
    return reply;
}

unsigned NFS_THISCALL VehiclePartDamageBehaviour::PoseEntry(
    VehiclePartDamageBehaviour* self, const void* matrix) {
    return self->Pose(matrix);
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0073e5e0, nfs::car::VehiclePartDamageBehaviour::PoseEntry);
NFS_DIAGNOSTIC_CODE(0x0073e5e0, nfs::car::VehiclePartDamageBehaviour::PoseEntry);
