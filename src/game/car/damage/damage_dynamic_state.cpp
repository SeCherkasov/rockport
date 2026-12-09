#include "game/car/damage/damagevehicle.h"

#include "core/hook.h"

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
}

unsigned DamageVehicle::WriteDynamicStateIncoming(const DamageVehicle* vehicle,
                                                  volatile unsigned* scratchWords,
                                                  const volatile unsigned* arguments) {
    const auto& owner = *static_cast<const volatile DamageVehicle*>(vehicle);
    auto* const scratch = reinterpret_cast<volatile Word*>(scratchWords);
    const auto* const cells = reinterpret_cast<const volatile Word*>(arguments);
    // Native 68CA60 snapshots all three source words before destination writes.
    // Keep its scratch stores and the late original S8 read in their own order:
    // both caller-owned homes and the native scratch may alias another input.
    const unsigned x = owner.field_9c;
    const unsigned y = owner.field_a0;
    scratch[0] = x;
    const unsigned z = owner.field_a4;
    const unsigned destination = cells[1];
    scratch[1] = y;
    const unsigned savedX = scratch[0];
    scratch[2] = z;
    const unsigned savedY = scratch[1];
    auto* const output = reinterpret_cast<volatile Word*>(destination + 0x20u);
    output[0] = savedX;
    const unsigned savedZ = scratch[2];
    output[1] = savedY;
    scratch[3] = 0x3f800000u;
    const unsigned one = scratch[3];
    output[2] = savedZ;
    output[3] = one;
    // Native replaces AL only after retaining the final fourth-word reply.
    return (one & 0xffffff00u) | 1u;
}

unsigned DamageVehicle::WriteDynamicState(void* destination) const {
    volatile unsigned scratch[4];
    volatile unsigned arguments[2]{0u, reinterpret_cast<unsigned>(destination)};
    return WriteDynamicStateIncoming(this, scratch, arguments);
}

unsigned NFS_THISCALL DamageVehicle::WriteDynamicStateEntry(const void*, unsigned, void*) {
    asm volatile("sub $16,%%esp\n\t.cfi_adjust_cfa_offset 16\n\t"
                 "lea 20(%%esp),%%edx\n\tmov %%esp,%%eax\n\tsub $0x60,%%ecx\n\t"
                 "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
                 "add $16,%%esp\n\t.cfi_adjust_cfa_offset -16\n\tret $8"
        : : [body] "i"(&WriteDynamicStateIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0068ca60, nfs::car::DamageVehicle::WriteDynamicStateEntry);
NFS_DIAGNOSTIC_CODE(0x0068ca60, nfs::car::DamageVehicle::WriteDynamicStateEntry);
