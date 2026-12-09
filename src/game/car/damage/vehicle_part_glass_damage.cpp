#include "game/car/damage/vehiclepartdamagebehaviour.h"

#include "core/hook.h"
#include "game/car/original_data/objects.h"

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
using Half = unsigned short __attribute__((may_alias));

// Borrowed prefixes: the same part records supply zone levels and visibility.
struct __attribute__((may_alias)) DamagePartView {
    volatile Half damageLevel;
    unsigned char unk_02[0x5f];
    volatile unsigned char hidden;
};
struct __attribute__((may_alias)) GlassStateView {
    unsigned unk_00;
    volatile Word key;
    volatile Word cachedState;
};
static_assert(offsetof(DamagePartView, hidden) == 0x61);
static_assert(offsetof(GlassStateView, key) == 4);
static_assert(offsetof(GlassStateView, cachedState) == 8);
static_assert(sizeof(GlassStateView) == 12);

unsigned Address(const void* value) { return reinterpret_cast<unsigned>(value); }
unsigned Read(unsigned address) {
    return *reinterpret_cast<const volatile Word*>(address);
}
const volatile Word* Cell(unsigned address) {
    return reinterpret_cast<const volatile Word*>(address);
}
DamagePartView* Part(VehiclePartDamageBehaviour* self, unsigned index) {
    // Integer address arithmetic preserves the native wrapped index product.
    return reinterpret_cast<DamagePartView*>(Read(Address(self) + 0x34u + index * 4u));
}
unsigned Holder(VehiclePartDamageBehaviour* self) {
    return Read(Address(self) + offsetof(VehiclePartDamageBehaviour, field_4));
}
GlassStateView* GlassRecord(unsigned holder, unsigned index) {
    return reinterpret_cast<GlassStateView*>(holder + 0x23cu + index * 12u);
}
void Stamp(GlassStateView* record, unsigned key) {
    record->key = key;
    record->cachedState = 0xffffffffu;
}

unsigned StampGlassSlot(VehiclePartDamageBehaviour* self, const volatile Word* selector,
        const volatile Word* slot, const volatile Word* quiet, bool last)
        __attribute__((noipa));
unsigned StampGlassSlot(VehiclePartDamageBehaviour* self, const volatile Word* selector,
        const volatile Word* slot, const volatile Word* quiet, bool last) {
    constexpr unsigned mark = 0x0a155545u;
    const unsigned selected = *selector;
    const bool wanted = Part(self, selected)->damageLevel != 0;
    const unsigned holder = Holder(self);
    if (holder == 0) return holder;
    const unsigned slotIndex = *slot;
    if (last && !wanted) {
        // Native's fifth quiet branch reads quiet before the record key.
        const unsigned quietKey = *quiet;
        GlassStateView* const record = GlassRecord(holder, slotIndex);
        const unsigned had = record->key;
        if (had != quietKey) Stamp(record, quietKey);
        return Address(record);
    }
    GlassStateView* const record = GlassRecord(holder, slotIndex);
    const unsigned had = record->key;
    if (!wanted) {
        const unsigned quietKey = *quiet;
        if (had != quietKey) Stamp(record, quietKey);
        return Address(record);
    }
    if (had != mark) Stamp(record, mark);
    // The first store may alias owner+4: reload the holder before shared state.
    GlassStateView* const shared = reinterpret_cast<GlassStateView*>(Holder(self) + 0x320u);
    const unsigned sharedKey = shared->key;
    if (sharedKey != mark) Stamp(shared, mark);
    return Address(shared);
}
}  // namespace

unsigned VehiclePartDamageBehaviour::ManageGlassDamage() {
    StampGlassSlot(this, Cell(NFS_AT(data_00904F38)), Cell(NFS_AT(data_00904F3C, 4)),
                   Cell(NFS_AT(data_00904F3C)), false);
    StampGlassSlot(this, Cell(NFS_AT(data_00904F48)), Cell(NFS_AT(data_00904F50)),
                   Cell(NFS_AT(data_00904F4C)), false);
    StampGlassSlot(this, Cell(NFS_AT(data_00904F58)), Cell(NFS_AT(data_00904F60)),
                   Cell(NFS_AT(data_00904F5C)), false);
    StampGlassSlot(this, Cell(NFS_AT(data_00904F68)), Cell(NFS_AT(data_00904F70)),
                   Cell(NFS_AT(data_00904F6C)), false);
    return StampGlassSlot(this, Cell(NFS_AT(data_00904F78)), Cell(NFS_AT(data_00904F80)),
                          Cell(NFS_AT(data_00904F7C)), true);
}

unsigned VehiclePartDamageBehaviour::HidePart(unsigned index) {
    if (index > 0x17u) return index;
    DamagePartView* const part = Part(this, index);
    part->hidden = 1;
    return Address(part);
}

unsigned NFS_THISCALL VehiclePartDamageBehaviour::ManageGlassDamageEntry(
    VehiclePartDamageBehaviour* self) {
    return self->ManageGlassDamage();
}
unsigned NFS_THISCALL VehiclePartDamageBehaviour::HidePartEntry(
    VehiclePartDamageBehaviour* self, unsigned index) {
    return self->HidePart(index);
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0074c210, nfs::car::VehiclePartDamageBehaviour::ManageGlassDamageEntry);
NFS_DIAGNOSTIC_CODE(0x0074c210, nfs::car::VehiclePartDamageBehaviour::ManageGlassDamageEntry);
NFS_BIND_CODE(0x0073e5c0, nfs::car::VehiclePartDamageBehaviour::HidePartEntry);
NFS_DIAGNOSTIC_CODE(0x0073e5c0, nfs::car::VehiclePartDamageBehaviour::HidePartEntry);
