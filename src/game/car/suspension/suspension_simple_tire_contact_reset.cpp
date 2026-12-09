#include "game/car/suspension/suspension_tire_construction.h"
#include "core/hook.h"

namespace nfs::car {

namespace {
using AliasWord = unsigned __attribute__((may_alias));
}

void SuspensionSimple_Tire::ResetContactState() {
    // Native keeps the receiver in ESI across the Wheel reset callback.
    auto* owner = this;
    asm volatile("" : "+r"(owner) :: "memory");
    owner->wheel.ResetContactState();

    // These are ordered word stores, including the floating-point literals.
    owner->unk_d4 = 0;
    owner->unk_c8 = 0;
    owner->unk_cc = 0;
    owner->unk_d0 = 0;
    owner->unk_d8 = 0;
    owner->unk_dc = 0;
    owner->unk_e0 = 0;
    owner->unk_e4 = 0x3f800000u;
    owner->unk_e8 = 0;
    owner->unk_ec = 0;
    owner->unk_f4 = 0;
    owner->unk_108 = 0x3f800000u;
    owner->unk_10c = 0;
    owner->unk_10d = 0;
    owner->unk_110 = 0;
    owner->unk_114 = 0;
    *reinterpret_cast<volatile AliasWord*>(&owner->unk_118) = 0x3f000000u;
}

void* NFS_THISCALL SuspensionSimple_Tire::ResetContactEntry(void* self) {
    static_cast<SuspensionSimple_Tire*>(self)->ResetContactState();
    // 68FE20 leaves the zero used for its stores in EAX, not the receiver.
    return nullptr;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0068fe20, nfs::car::SuspensionSimple_Tire::ResetContactEntry);
NFS_DIAGNOSTIC_CODE(0x0068fe20, nfs::car::SuspensionSimple_Tire::ResetContactEntry);
