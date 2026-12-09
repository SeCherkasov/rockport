#include "game/car/damage/damageracer.h"

#include "core/hook.h"
#include "game/car/damage/damagevehicle.h"

namespace nfs::car {
namespace {
using RawWord = unsigned __attribute__((may_alias));

void ClearWord(DamageRacer* damage, unsigned offset) {
    *reinterpret_cast<volatile RawWord*>(
        reinterpret_cast<unsigned char*>(damage) + offset) = 0u;
}
}  // namespace

unsigned DamageRacer::ResetDamage() {
    DamageVehicle::ResetDamageComponents(reinterpret_cast<DamageVehicle*>(this));
    // Native clears four countdown words, then the packed state bytes.
    ClearWord(this, offsetof(DamageRacer, field_c4));
    ClearWord(this, offsetof(DamageRacer, field_c4) + 4u);
    ClearWord(this, offsetof(DamageRacer, field_c4) + 8u);
    ClearWord(this, offsetof(DamageRacer, field_c4) + 12u);
    ClearWord(this, offsetof(DamageRacer, field_d4));
    return 0u;
}

unsigned NFS_THISCALL DamageRacer::ResetDamageEntry(void* listener) {
    auto* const damage = reinterpret_cast<DamageRacer*>(
        reinterpret_cast<unsigned>(listener) - 0x4cu);
    return damage->ResetDamage();
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0069c930, nfs::car::DamageRacer::ResetDamageEntry);
NFS_DIAGNOSTIC_CODE(0x0069c930, nfs::car::DamageRacer::ResetDamageEntry);
