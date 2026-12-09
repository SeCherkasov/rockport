#include "game/car/damage/damage_zone_catalog.h"
#include "game/car/damage/impact_stimulus_keys.h"

#include "core/hook.h"
#include "core/original_data/copy.h"

namespace nfs::car {

namespace detail {
constinit DamageZoneSystemName damageZoneSystemNames[kDamageZoneCount]{};
}

NFS_COPY_DATA(0x00904B78)
DamageZonePartMappingTable damageZonePartMappings = {
    {0x00000000u, 0x0000000cu}, {0x00000000u, 0x0000000bu},
    {0x00000000u, 0x00000002u}, {0x00000000u, 0x0000000au},
    {0x00000000u, 0x00000003u}, {0x00000000u, 0x00000002u},
    {0x00000000u, 0x00000006u}, {0x00000000u, 0x00000007u},
    {0x00000000u, 0x00000008u}, {0x00000000u, 0x00000009u},
    {0x00000000u, 0x00000001u}, {0x00000000u, 0x00000011u},
    {0x00000000u, 0x00000012u}, {0x00000000u, 0x00000013u},
    {0x00000000u, 0x00000014u}, {0x00000001u, 0x0000000fu},
    {0x00000001u, 0x00000010u}, {0x00000001u, 0x00000002u},
    {0x00000001u, 0x00000006u}, {0x00000001u, 0x00000007u},
    {0x00000001u, 0x00000008u}, {0x00000001u, 0x00000009u},
    {0x00000001u, 0x00000001u}, {0x00000001u, 0x00000011u},
    {0x00000001u, 0x00000012u}, {0x00000001u, 0x00000013u},
    {0x00000001u, 0x00000014u}, {0x00000002u, 0x00000015u},
    {0x00000002u, 0x00000016u}, {0x00000002u, 0x00000012u},
    {0x00000002u, 0x00000011u}, {0x00000002u, 0x00000003u},
    {0x00000002u, 0x00000002u}, {0x00000002u, 0x00000006u},
    {0x00000002u, 0x00000007u}, {0x00000002u, 0x00000008u},
    {0x00000002u, 0x00000009u}, {0x00000002u, 0x00000001u},
    {0x00000002u, 0x00000011u}, {0x00000002u, 0x00000012u},
    {0x00000002u, 0x00000013u}, {0x00000002u, 0x00000014u},
    {0x00000003u, 0x0000000du}, {0x00000003u, 0x0000000eu},
    {0x00000003u, 0x00000002u}, {0x00000003u, 0x00000003u},
    {0x00000003u, 0x00000006u}, {0x00000003u, 0x00000007u},
    {0x00000003u, 0x00000008u}, {0x00000003u, 0x00000009u},
    {0x00000003u, 0x00000001u}, {0x00000003u, 0x00000011u},
    {0x00000003u, 0x00000012u}, {0x00000003u, 0x00000013u},
    {0x00000003u, 0x00000014u}, {0x00000004u, 0x0000000au},
    {0x00000004u, 0x00000002u}, {0x00000004u, 0x00000006u},
    {0x00000004u, 0x00000007u}, {0x00000004u, 0x00000008u},
    {0x00000004u, 0x00000009u}, {0x00000004u, 0x00000012u},
    {0x00000004u, 0x00000001u}, {0x00000004u, 0x00000011u},
    {0x00000004u, 0x00000012u}, {0x00000004u, 0x00000013u},
    {0x00000004u, 0x00000014u}, {0x00000006u, 0x0000000fu},
    {0x00000006u, 0x00000002u}, {0x00000006u, 0x00000006u},
    {0x00000006u, 0x00000007u}, {0x00000006u, 0x00000008u},
    {0x00000006u, 0x00000009u}, {0x00000006u, 0x00000011u},
    {0x00000006u, 0x00000001u}, {0x00000006u, 0x00000011u},
    {0x00000006u, 0x00000012u}, {0x00000006u, 0x00000013u},
    {0x00000006u, 0x00000014u}, {0x00000005u, 0x0000000au},
    {0x00000005u, 0x00000002u}, {0x00000005u, 0x00000006u},
    {0x00000005u, 0x00000007u}, {0x00000005u, 0x00000008u},
    {0x00000005u, 0x00000009u}, {0x00000005u, 0x00000001u},
    {0x00000005u, 0x00000011u}, {0x00000005u, 0x00000012u},
    {0x00000005u, 0x00000013u}, {0x00000005u, 0x00000014u},
    {0x00000007u, 0x0000000fu}, {0x00000007u, 0x00000002u},
    {0x00000007u, 0x00000006u}, {0x00000007u, 0x00000007u},
    {0x00000007u, 0x00000008u}, {0x00000007u, 0x00000009u},
    {0x00000007u, 0x00000001u}, {0x00000007u, 0x00000011u},
    {0x00000007u, 0x00000012u}, {0x00000007u, 0x00000013u},
    {0x00000007u, 0x00000014u}, {0x00000008u, 0x0000000bu},
    {0x00000008u, 0x00000003u}, {0x00000008u, 0x0000000au},
    {0x00000008u, 0x00000002u}, {0x00000008u, 0x0000000fu},
    {0x00000008u, 0x0000000du}, {0x00000008u, 0x0000000eu},
    {0x00000008u, 0x00000015u}, {0x00000008u, 0x00000016u},
    {0x00000008u, 0x00000006u}, {0x00000008u, 0x00000007u},
    {0x00000008u, 0x00000008u}, {0x00000008u, 0x00000009u},
    {0x00000008u, 0x00000001u}, {0x00000008u, 0x00000011u},
    {0x00000008u, 0x00000012u}, {0x00000008u, 0x00000013u},
    {0x00000008u, 0x00000014u}, {0x0000ffffu, 0x0000ffffu}
};
namespace {
using Word = unsigned __attribute__((may_alias));
// DamageVehicle caps its loops at six impact keys and two damage keys;
// SmackablePhysicsObject can emit all seven impact keys.
using StimulusKeys = std::uint32_t[7];
constexpr StimulusKeys damageStimuli{
    0x5e6906cdu, 0xd26da825u, 0xc2e881efu, 0x69f4a3bau,
    0x72f7c774u, 0x79c5aa6au, 0x95d2a082u
};
constexpr const StimulusKeys& impactStimuli=detail::impactStimulusKeys;

unsigned ReadStimulus(const volatile StimulusKeys& keys, unsigned index) {
    return keys[index];
}

volatile Word* WriteWords(unsigned address) {
    return reinterpret_cast<volatile Word*>(address);
}
}  // namespace

unsigned* DamageZoneCatalog::ReadSystemNameIncoming(const volatile unsigned* arguments) {
    const unsigned zone = arguments[1];
    const unsigned output = arguments[0];
    const volatile auto& row = detail::DamageZoneSystemNameAt(zone);
    auto* destination = WriteWords(output);
    // Preserve the four interleaved reads/stores when output overlaps a row.
    destination[0] = row.hash64Low;
    destination[1] = row.hash64High;
    destination[2] = row.hash;
    destination[3] = reinterpret_cast<unsigned>(row.name);
    return reinterpret_cast<unsigned*>(output);
}

unsigned* DamageZoneCatalog::ReadDamageStimulusIncoming(const volatile unsigned* arguments) {
    const unsigned index = arguments[1];
    const unsigned value = ReadStimulus(damageStimuli, index);
    // Native reads the caller's output word only after the table value.
    const unsigned output = arguments[0];
    *WriteWords(output) = value;
    return reinterpret_cast<unsigned*>(output);
}

unsigned* DamageZoneCatalog::ReadImpactStimulusIncoming(const volatile unsigned* arguments) {
    const unsigned index = arguments[1];
    const unsigned value = ReadStimulus(impactStimuli, index);
    // Native reads the caller's output word only after the table value.
    const unsigned output = arguments[0];
    *WriteWords(output) = value;
    return reinterpret_cast<unsigned*>(output);
}

unsigned* DamageZoneCatalog::ReadSystemName(unsigned* output, unsigned zone) {
    volatile unsigned arguments[2]{reinterpret_cast<unsigned>(output), zone};
    return ReadSystemNameIncoming(arguments);
}

unsigned* DamageZoneCatalog::ReadSystemNameEntry(unsigned*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : [body] "i"(&ReadSystemNameIncoming) : "memory");
}

unsigned* DamageZoneCatalog::ReadDamageStimulus(unsigned* output, unsigned index) {
    volatile unsigned arguments[2]{reinterpret_cast<unsigned>(output), index};
    return ReadDamageStimulusIncoming(arguments);
}

unsigned* DamageZoneCatalog::ReadDamageStimulusEntry(unsigned*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : [body] "i"(&ReadDamageStimulusIncoming) : "memory");
}

unsigned* DamageZoneCatalog::ReadImpactStimulus(unsigned* output, unsigned index) {
    volatile unsigned arguments[2]{reinterpret_cast<unsigned>(output), index};
    return ReadImpactStimulusIncoming(arguments);
}

unsigned* DamageZoneCatalog::ReadImpactStimulusEntry(unsigned*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : [body] "i"(&ReadImpactStimulusIncoming) : "memory");
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00768bb0, nfs::car::DamageZoneCatalog::ReadSystemNameEntry);
NFS_DIAGNOSTIC_CODE(0x00768bb0, nfs::car::DamageZoneCatalog::ReadSystemNameEntry);
NFS_BIND_CODE(0x00768be0, nfs::car::DamageZoneCatalog::ReadDamageStimulusEntry);
NFS_DIAGNOSTIC_CODE(0x00768be0, nfs::car::DamageZoneCatalog::ReadDamageStimulusEntry);
NFS_BIND_CODE(0x00768c00, nfs::car::DamageZoneCatalog::ReadImpactStimulusEntry);
NFS_DIAGNOSTIC_CODE(0x00768c00, nfs::car::DamageZoneCatalog::ReadImpactStimulusEntry);
