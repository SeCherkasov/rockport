#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::car {

namespace detail {

struct DamageZoneSystemName {
    unsigned hash64Low;
    unsigned hash64High;
    unsigned hash;
    const char* name;
};
static_assert(sizeof(DamageZoneSystemName) == 0x10);
static_assert(offsetof(DamageZoneSystemName, hash64High) == 4);
static_assert(offsetof(DamageZoneSystemName, hash) == 8);
static_assert(offsetof(DamageZoneSystemName, name) == 0x0c);

inline constexpr unsigned kDamageZoneCount = 10;

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern DamageZoneSystemName damageZoneSystemNames[kDamageZoneCount];
#endif

inline DamageZoneSystemName& DamageZoneSystemNameAt(unsigned zone) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    const auto base = reinterpret_cast<std::uintptr_t>(damageZoneSystemNames);
#else
    constexpr std::uintptr_t base = 0x009b3960u;
#endif
    // The binary entry accepts an unchecked 32-bit row offset.
    return *reinterpret_cast<DamageZoneSystemName*>(
        base + zone * static_cast<unsigned>(sizeof(DamageZoneSystemName)));
}

}  // namespace detail

struct DamageZonePartMapping {
    std::uint32_t zone;
    std::uint32_t part;
};
static_assert(sizeof(DamageZonePartMapping) == 8);
using DamageZonePartMappingTable = DamageZonePartMapping[120];

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern DamageZonePartMappingTable damageZonePartMappings __asm__("damage_zone_part_mappings");
#endif

// Damage-zone names and stimulus identifiers retain their resource word layout.
struct DamageZoneCatalog {
    static const DamageZonePartMapping* PartMappings() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return damageZonePartMappings;
#else
        return reinterpret_cast<const DamageZonePartMapping*>(0x00904b78u);
#endif
    }

    static unsigned* ReadSystemName(unsigned* output, unsigned zone);
    static unsigned* ReadDamageStimulus(unsigned* output, unsigned index);
    static unsigned* ReadImpactStimulus(unsigned* output, unsigned index);

    static unsigned* ReadSystemNameEntry(unsigned*, unsigned) __attribute__((naked, noipa));
    static unsigned* ReadDamageStimulusEntry(unsigned*, unsigned) __attribute__((naked, noipa));
    static unsigned* ReadImpactStimulusEntry(unsigned*, unsigned) __attribute__((naked, noipa));

private:
    static unsigned* ReadSystemNameIncoming(const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned* ReadDamageStimulusIncoming(const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned* ReadImpactStimulusIncoming(const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
};
}  // namespace nfs::car
