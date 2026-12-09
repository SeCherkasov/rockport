#include "game/car/damage/vehiclepartdamagebehaviour.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "game/frontend/legacy/rideinfo.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::world { int NFS_THISCALL Rebuild_755800(void*); }

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
unsigned Address(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
unsigned Read(const void* pointer, unsigned offset) {
    return *reinterpret_cast<const volatile Word*>(Address(pointer) + offset);
}
volatile Word& PreviewTimer() {
    return *reinterpret_cast<volatile Word*>(NFS_AT(data_00904F94));
}
volatile Word& PreviewLevel() {
    return *reinterpret_cast<volatile Word*>(NFS_AT(bss_009B0A84));
}
}  // namespace

unsigned VehiclePartDamageBehaviour::RefreshDamageModels() {
    void* const attached = reinterpret_cast<void*>(Read(this, 4));
    if (attached == nullptr) return 0;
    auto* const ride = reinterpret_cast<frontend::RideInfo*>(Read(attached, 0x84));
    if (ride != nullptr) frontend::RideInfo::UpdatePartsEnabled(ride);
    // Updating the parts may replace the attached object. Read it again.
    void* const refreshed = reinterpret_cast<void*>(Read(this, 4));
    return static_cast<unsigned>(world::Rebuild_755800(refreshed));
}

// The same sequence is inlined in packed damage (0x75A7F5) and preview
// (0x75A876). The independent entry at 0x758740 returns the rebuild reply.
unsigned NFS_THISCALL VehiclePartDamageBehaviour::RefreshDamageModelsEntry(
        VehiclePartDamageBehaviour* self) {
    return self->RefreshDamageModels();
}

unsigned VehiclePartDamageBehaviour::ApplyPackedZoneDamageIncoming(
        VehiclePartDamageBehaviour* subject, const volatile unsigned* originalHome) {
    auto* const self = Opaque(subject);
    unsigned count = Read(self, 8);
    if (count != 0) {
        // Native reads S4 only on the nonempty path, then holds the pointer.
        const void* const packed = reinterpret_cast<const void*>(*originalHome);
        unsigned index = 0;
        unsigned shift = 0;
        do {
            const unsigned level = (Read(packed, 0) >> (shift & 31u)) & 7u;
            self->SetZoneDamage(index, static_cast<int>(level));
            count = Read(self, 8);
            ++index;
            shift += 3u;
        } while (index < count);
    }
    return self->RefreshDamageModels();
}

unsigned VehiclePartDamageBehaviour::ApplyPackedZoneDamage(const unsigned* packed) {
    volatile unsigned home = Address(packed);
    return ApplyPackedZoneDamageIncoming(this, &home);
}

unsigned NFS_THISCALL VehiclePartDamageBehaviour::ApplyPackedZoneDamageEntry(
        VehiclePartDamageBehaviour*, const unsigned*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [body] "i"(&ApplyPackedZoneDamageIncoming) : "memory");
}

unsigned VehiclePartDamageBehaviour::TickDamagePreview() {
    const unsigned remaining = PreviewTimer() - 1u;
    PreviewTimer() = remaining;
    if (remaining != 0) return remaining;
    const unsigned next = PreviewLevel() + 1u;
    PreviewTimer() = 30u;
    PreviewLevel() = next;
    if (next > 1u) PreviewLevel() = 0;
    unsigned count = Read(this, 8);
    if (count != 0) {
        unsigned index = 0;
        do {
            const unsigned level = PreviewLevel();
            SetZoneDamage(index, __builtin_bit_cast(int, level));
            count = Read(this, 8);
            ++index;
        } while (index < count);
    }
    return RefreshDamageModels();
}

unsigned NFS_THISCALL VehiclePartDamageBehaviour::TickDamagePreviewEntry(
        VehiclePartDamageBehaviour* self) {
    return Opaque(self)->TickDamagePreview();
}
}  // namespace nfs::car

NFS_BIND_CODE(0x00758740, nfs::car::VehiclePartDamageBehaviour::RefreshDamageModelsEntry);
NFS_DIAGNOSTIC_CODE(0x00758740, nfs::car::VehiclePartDamageBehaviour::RefreshDamageModelsEntry);
NFS_BIND_CODE(0x0075a7c0, nfs::car::VehiclePartDamageBehaviour::ApplyPackedZoneDamageEntry);
NFS_DIAGNOSTIC_CODE(0x0075a7c0, nfs::car::VehiclePartDamageBehaviour::ApplyPackedZoneDamageEntry);
NFS_BIND_CODE(0x0075a820, nfs::car::VehiclePartDamageBehaviour::TickDamagePreviewEntry);
NFS_DIAGNOSTIC_CODE(0x0075a820, nfs::car::VehiclePartDamageBehaviour::TickDamagePreviewEntry);
