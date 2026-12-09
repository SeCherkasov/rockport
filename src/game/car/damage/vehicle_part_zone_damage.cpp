#include "game/car/damage/vehiclepartdamagebehaviour.h"

#include <bit>
#include <cstdint>

#include "core/hook.h"
#include "game/frontend/legacy/rideinfo.h"

namespace nfs::car {

namespace {
using Word = unsigned __attribute__((may_alias));
using Half = unsigned short __attribute__((may_alias));

// These are the prefixes read by 75A730, not allocation-size declarations.
struct __attribute__((may_alias)) ZoneDamageRecord {
    unsigned unk_00;
    volatile Half damageLevel;
    unsigned char unk_06[6];
    volatile Word partsBegin;
    volatile Word partsEnd;
};
struct __attribute__((may_alias)) PartDamageRecord {
    volatile Half damageLevel;
    unsigned char unk_02[6];
    volatile Word variants[2];
};
static_assert(offsetof(ZoneDamageRecord, damageLevel) == 4);
static_assert(offsetof(ZoneDamageRecord, partsBegin) == 0xc);
static_assert(offsetof(ZoneDamageRecord, partsEnd) == 0x10);
static_assert(offsetof(PartDamageRecord, variants) == 8);

unsigned ReadWord(unsigned address) {
    return *reinterpret_cast<const volatile Word*>(address);
}
template <class T>
T* ReadPointer(unsigned address) {
    return reinterpret_cast<T*>(ReadWord(address));
}
}  // namespace

unsigned VehiclePartDamageBehaviour::SetZoneDamageIncoming(
    VehiclePartDamageBehaviour* owner, const volatile unsigned* arguments) {
    const unsigned index = arguments[0];
    auto* const zone = ReadPointer<ZoneDamageRecord>(
        reinterpret_cast<unsigned>(owner) + offsetof(VehiclePartDamageBehaviour, field_c) + index * 4u);
    // Native preserves the original index in EAX on the missing-zone branch.
    if (zone == nullptr) return index;
    const Half initialLevel = *reinterpret_cast<const volatile Half*>(arguments + 1);
    zone->damageLevel = initialLevel;

    unsigned partIndex = 0;
    for (;;) {
        const unsigned begin = zone->partsBegin;
        const int count = begin == 0u ? 0 : std::bit_cast<int>(zone->partsEnd - begin) >> 2;
        if (std::bit_cast<int>(partIndex) >= count) return static_cast<unsigned>(count);
        // Native reloads the begin pointer after computing and testing count.
        const unsigned slot = ReadWord(zone->partsBegin + partIndex * 4u);
        auto* const part = ReadPointer<PartDamageRecord>(
            reinterpret_cast<unsigned>(owner) + offsetof(VehiclePartDamageBehaviour, field_34) + slot * 4u);
        if (part != nullptr) {
            int level = part->damageLevel;
            const int requested = std::bit_cast<int>(arguments[1]);
            if (level <= requested) level = requested;
            if (level >= 1) level = 1;
            part->damageLevel = static_cast<Half>(level);
            const unsigned vehicle = ReadWord(reinterpret_cast<unsigned>(owner) +
                                              offsetof(VehiclePartDamageBehaviour, field_4));
            auto* const ride = ReadPointer<frontend::RideInfo>(vehicle + 0x84u);
            if (ride != nullptr) {
                auto* const variant = reinterpret_cast<void*>(part->variants[level]);
                frontend::RideInfo::SetPart(ride, std::bit_cast<int>(slot), variant, 0);
            }
            owner->ManageGlassDamage();
        }
        ++partIndex;
    }
}

unsigned VehiclePartDamageBehaviour::SetZoneDamage(unsigned index, int level) {
    volatile unsigned arguments[2]{index, std::bit_cast<unsigned>(level)};
    return SetZoneDamageIncoming(this, arguments);
}

unsigned NFS_THISCALL VehiclePartDamageBehaviour::SetZoneDamageEntry(
    VehiclePartDamageBehaviour*, unsigned, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 : : [body] "i"(&SetZoneDamageIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0075a730, nfs::car::VehiclePartDamageBehaviour::SetZoneDamageEntry);
NFS_DIAGNOSTIC_CODE(0x0075a730, nfs::car::VehiclePartDamageBehaviour::SetZoneDamageEntry);
