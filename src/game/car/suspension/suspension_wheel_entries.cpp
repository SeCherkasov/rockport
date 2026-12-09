#include "game/car/suspension/suspension_wheel.h"
#include "core/hook.h"
#include "game/car/suspension/suspension_base.h"
#include "game/car/suspension/suspension_tire_construction.h"
#include "game/car/suspension/suspensionracer.h"
#include "game/car/suspension/suspensionracer_tire.h"
#include "game/car/suspension/suspensionsimple.h"
#include "game/car/suspension/suspensionspline.h"
#include "game/car/suspension/suspensiontraffic.h"
#include "game/car/suspension/suspensiontrailer.h"
#include "game/car/suspension/wheel.h"

#include <cstdint>
#include <type_traits>

namespace nfs::car {
void ConfigureWheelBorrowed(SuspensionWheel* self, WheelConfigureArguments* arguments) {
    self->ConfigureContact(*arguments);
}
// Retain the original formal cells: the third is scratch and the first two
// are reread across publications and the existing angle callback.
__attribute__((naked, noipa))
void NFS_THISCALL SuspensionWheel::ConfigureContactEntry(void*, float, float, float, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $16"
                 :: "i"(&ConfigureWheelBorrowed) : "memory");
}
} // namespace nfs::car
NFS_BIND_CODE(0x00690da0, nfs::car::SuspensionWheel::ConfigureContactEntry);
NFS_DIAGNOSTIC_CODE(0x00690da0, nfs::car::SuspensionWheel::ConfigureContactEntry);


namespace nfs::car {

enum class WheelProperty : unsigned {
    WorldPosition = offsetof(SuspensionWheel, worldPosition),
    Anchor = offsetof(SuspensionWheel, anchor),
    GroundNormal = offsetof(SuspensionWheel, groundNormal),
    SurfaceAttributes = offsetof(Wheel, surfaceAttributes),
    Velocity = offsetof(SuspensionWheel, velocity),
};

template <class Suspension>
constexpr std::size_t WheelArrayOffset() {
    if constexpr (std::is_same_v<Suspension, SuspensionSpline>) {
        return offsetof(SuspensionSpline, field_180);
    } else {
        return offsetof(Suspension, wheels);
    }
}
static_assert(WheelArrayOffset<SuspensionRacer>() - offsetof(SuspensionBase, suspensionInterface) == 0x168);
static_assert(WheelArrayOffset<SuspensionTraffic>() - offsetof(SuspensionBase, suspensionInterface) == 0xb0);
static_assert(WheelArrayOffset<SuspensionSimple>() - offsetof(SuspensionBase, suspensionInterface) == 0xe0);
static_assert(WheelArrayOffset<SuspensionTrailer>() - offsetof(SuspensionBase, suspensionInterface) == 0xa8);
static_assert(WheelArrayOffset<SuspensionSpline>() - offsetof(SuspensionBase, suspensionInterface) == 0x134);

enum class SplineTireReadout : std::size_t {
    RoadHeight = offsetof(Wheel, field_48),
};

enum class RacerTireReadout : std::size_t {
    RoadHeight = offsetof(SuspensionRacer_Tire, field_48),
};

enum class TrafficTireReadout : std::size_t {
    RoadHeight = offsetof(Wheel, field_48),
    Compression = offsetof(Wheel, field_78),
    State108 = offsetof(SuspensionTraffic_Tire, unk_108),
    AngularVelocity = offsetof(SuspensionTraffic_Tire, unk_d0),
    Radius = offsetof(SuspensionTraffic_Tire, radius),
    Load = offsetof(SuspensionTraffic_Tire, unk_e4),
    RollingResidual = offsetof(SuspensionTraffic_Tire, unk_d4),
    StateFC = offsetof(SuspensionTraffic_Tire, unk_fc),
};

enum class SimpleTireReadout : std::size_t {
    RoadHeight = offsetof(Wheel, field_48),
    Compression = offsetof(Wheel, field_78),
    State100 = offsetof(SuspensionSimple_Tire, unk_100),
    State108 = offsetof(SuspensionSimple_Tire, unk_108),
    State118 = offsetof(SuspensionSimple_Tire, unk_118),
    AngularVelocity = offsetof(SuspensionSimple_Tire, unk_d0),
    Radius = offsetof(SuspensionSimple_Tire, radius),
    StateE8 = offsetof(SuspensionSimple_Tire, unk_e8),
    RollingResidual = offsetof(SuspensionSimple_Tire, unk_d4),
    StateEC = offsetof(SuspensionSimple_Tire, unk_ec),
};

enum class TrailerTireReadout : std::size_t {
    RoadHeight = offsetof(Wheel, field_48),
    Compression = offsetof(Wheel, field_78),
    State104 = offsetof(SuspensionTrailer_Tire, unk_104),
    AngularVelocity = offsetof(SuspensionTrailer_Tire, unk_d0),
    Radius = offsetof(SuspensionTrailer_Tire, radius),
    Load = offsetof(SuspensionTrailer_Tire, unk_e4),
    RollingResidual = offsetof(SuspensionTrailer_Tire, unk_d4),
};

// The copied suspension tables pass an unchecked index on the stack. Preserve
// the original EAX index, ECX wheel pointer, and direct F32-to-ST0 load.
template <class Suspension, auto Readout>
__attribute__((naked, noipa))
float NFS_THISCALL ReadTireFloat(const sim::RegisteredInterface*, unsigned) {
    constexpr auto wheelArray = WheelArrayOffset<Suspension>() -
                                offsetof(SuspensionBase, suspensionInterface);
    asm volatile("mov 4(%%esp),%%eax\n\t"
                 "mov %c0(%%ecx,%%eax,4),%%ecx\n\t"
                 "flds %c1(%%ecx)\n\tret $4"
                 :: "i"(wheelArray), "i"(static_cast<std::size_t>(Readout))
                 : "memory");
}

template <WheelProperty Property>
using WheelPropertyValue = std::conditional_t<Property == WheelProperty::SurfaceAttributes,
                                               attrib::CollectionHandle, SuspensionWheel::Vector>;

template <class Suspension, WheelProperty Property>
__attribute__((noipa))
WheelPropertyValue<Property>* NFS_THISCALL ReadWheelProperty(
    const sim::RegisteredInterface* suspension, unsigned index) {
    constexpr auto wheelArray = WheelArrayOffset<Suspension>() -
                                offsetof(SuspensionBase, suspensionInterface);
    // The native wheel index is unchecked. Keep the 32-bit address arithmetic
    // and return the field address without dereferencing the wheel itself.
    const auto slot = reinterpret_cast<std::uintptr_t>(suspension) +
                      wheelArray + index * sizeof(std::uintptr_t);
    std::uintptr_t wheel;
    __builtin_memcpy(&wheel, reinterpret_cast<const void*>(slot), sizeof wheel);
    return reinterpret_cast<WheelPropertyValue<Property>*>(
        wheel + static_cast<unsigned>(Property));
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006a95a0, nfs::car::ReadWheelProperty<nfs::car::SuspensionRacer, nfs::car::WheelProperty::WorldPosition>);
NFS_DIAGNOSTIC_CODE(0x006a95a0, nfs::car::ReadWheelProperty<nfs::car::SuspensionRacer, nfs::car::WheelProperty::WorldPosition>);
NFS_BIND_CODE(0x006a95c0, nfs::car::ReadWheelProperty<nfs::car::SuspensionRacer, nfs::car::WheelProperty::Anchor>);
NFS_DIAGNOSTIC_CODE(0x006a95c0, nfs::car::ReadWheelProperty<nfs::car::SuspensionRacer, nfs::car::WheelProperty::Anchor>);
NFS_BIND_CODE(0x006a9630, nfs::car::ReadWheelProperty<nfs::car::SuspensionRacer, nfs::car::WheelProperty::GroundNormal>);
NFS_DIAGNOSTIC_CODE(0x006a9630, nfs::car::ReadWheelProperty<nfs::car::SuspensionRacer, nfs::car::WheelProperty::GroundNormal>);
NFS_BIND_CODE(0x006a9680, nfs::car::ReadWheelProperty<nfs::car::SuspensionRacer, nfs::car::WheelProperty::SurfaceAttributes>);
NFS_DIAGNOSTIC_CODE(0x006a9680, nfs::car::ReadWheelProperty<nfs::car::SuspensionRacer, nfs::car::WheelProperty::SurfaceAttributes>);
NFS_BIND_CODE(0x006a96a0, nfs::car::ReadWheelProperty<nfs::car::SuspensionRacer, nfs::car::WheelProperty::Velocity>);
NFS_DIAGNOSTIC_CODE(0x006a96a0, nfs::car::ReadWheelProperty<nfs::car::SuspensionRacer, nfs::car::WheelProperty::Velocity>);

NFS_BIND_CODE(0x006ab120, nfs::car::ReadWheelProperty<nfs::car::SuspensionTraffic, nfs::car::WheelProperty::WorldPosition>);
NFS_DIAGNOSTIC_CODE(0x006ab120, nfs::car::ReadWheelProperty<nfs::car::SuspensionTraffic, nfs::car::WheelProperty::WorldPosition>);
NFS_BIND_CODE(0x006ab140, nfs::car::ReadWheelProperty<nfs::car::SuspensionTraffic, nfs::car::WheelProperty::Anchor>);
NFS_DIAGNOSTIC_CODE(0x006ab140, nfs::car::ReadWheelProperty<nfs::car::SuspensionTraffic, nfs::car::WheelProperty::Anchor>);
NFS_BIND_CODE(0x006ab1b0, nfs::car::ReadWheelProperty<nfs::car::SuspensionTraffic, nfs::car::WheelProperty::GroundNormal>);
NFS_DIAGNOSTIC_CODE(0x006ab1b0, nfs::car::ReadWheelProperty<nfs::car::SuspensionTraffic, nfs::car::WheelProperty::GroundNormal>);
NFS_BIND_CODE(0x006ab200, nfs::car::ReadWheelProperty<nfs::car::SuspensionTraffic, nfs::car::WheelProperty::SurfaceAttributes>);
NFS_DIAGNOSTIC_CODE(0x006ab200, nfs::car::ReadWheelProperty<nfs::car::SuspensionTraffic, nfs::car::WheelProperty::SurfaceAttributes>);
NFS_BIND_CODE(0x006ab220, nfs::car::ReadWheelProperty<nfs::car::SuspensionTraffic, nfs::car::WheelProperty::Velocity>);
NFS_DIAGNOSTIC_CODE(0x006ab220, nfs::car::ReadWheelProperty<nfs::car::SuspensionTraffic, nfs::car::WheelProperty::Velocity>);

NFS_BIND_CODE(0x006ac2b0, nfs::car::ReadWheelProperty<nfs::car::SuspensionSimple, nfs::car::WheelProperty::WorldPosition>);
NFS_DIAGNOSTIC_CODE(0x006ac2b0, nfs::car::ReadWheelProperty<nfs::car::SuspensionSimple, nfs::car::WheelProperty::WorldPosition>);
NFS_BIND_CODE(0x006ac2d0, nfs::car::ReadWheelProperty<nfs::car::SuspensionSimple, nfs::car::WheelProperty::Anchor>);
NFS_DIAGNOSTIC_CODE(0x006ac2d0, nfs::car::ReadWheelProperty<nfs::car::SuspensionSimple, nfs::car::WheelProperty::Anchor>);
NFS_BIND_CODE(0x006ac340, nfs::car::ReadWheelProperty<nfs::car::SuspensionSimple, nfs::car::WheelProperty::GroundNormal>);
NFS_DIAGNOSTIC_CODE(0x006ac340, nfs::car::ReadWheelProperty<nfs::car::SuspensionSimple, nfs::car::WheelProperty::GroundNormal>);
NFS_BIND_CODE(0x006ac390, nfs::car::ReadWheelProperty<nfs::car::SuspensionSimple, nfs::car::WheelProperty::SurfaceAttributes>);
NFS_DIAGNOSTIC_CODE(0x006ac390, nfs::car::ReadWheelProperty<nfs::car::SuspensionSimple, nfs::car::WheelProperty::SurfaceAttributes>);
NFS_BIND_CODE(0x006ac3b0, nfs::car::ReadWheelProperty<nfs::car::SuspensionSimple, nfs::car::WheelProperty::Velocity>);
NFS_DIAGNOSTIC_CODE(0x006ac3b0, nfs::car::ReadWheelProperty<nfs::car::SuspensionSimple, nfs::car::WheelProperty::Velocity>);

NFS_BIND_CODE(0x006ad370, nfs::car::ReadWheelProperty<nfs::car::SuspensionTrailer, nfs::car::WheelProperty::WorldPosition>);
NFS_DIAGNOSTIC_CODE(0x006ad370, nfs::car::ReadWheelProperty<nfs::car::SuspensionTrailer, nfs::car::WheelProperty::WorldPosition>);
NFS_BIND_CODE(0x006ad390, nfs::car::ReadWheelProperty<nfs::car::SuspensionTrailer, nfs::car::WheelProperty::Anchor>);
NFS_DIAGNOSTIC_CODE(0x006ad390, nfs::car::ReadWheelProperty<nfs::car::SuspensionTrailer, nfs::car::WheelProperty::Anchor>);
NFS_BIND_CODE(0x006ad400, nfs::car::ReadWheelProperty<nfs::car::SuspensionTrailer, nfs::car::WheelProperty::GroundNormal>);
NFS_DIAGNOSTIC_CODE(0x006ad400, nfs::car::ReadWheelProperty<nfs::car::SuspensionTrailer, nfs::car::WheelProperty::GroundNormal>);
NFS_BIND_CODE(0x006ad450, nfs::car::ReadWheelProperty<nfs::car::SuspensionTrailer, nfs::car::WheelProperty::SurfaceAttributes>);
NFS_DIAGNOSTIC_CODE(0x006ad450, nfs::car::ReadWheelProperty<nfs::car::SuspensionTrailer, nfs::car::WheelProperty::SurfaceAttributes>);
NFS_BIND_CODE(0x006ad470, nfs::car::ReadWheelProperty<nfs::car::SuspensionTrailer, nfs::car::WheelProperty::Velocity>);
NFS_DIAGNOSTIC_CODE(0x006ad470, nfs::car::ReadWheelProperty<nfs::car::SuspensionTrailer, nfs::car::WheelProperty::Velocity>);

NFS_BIND_CODE(0x006ae300, nfs::car::ReadWheelProperty<nfs::car::SuspensionSpline, nfs::car::WheelProperty::WorldPosition>);
NFS_DIAGNOSTIC_CODE(0x006ae300, nfs::car::ReadWheelProperty<nfs::car::SuspensionSpline, nfs::car::WheelProperty::WorldPosition>);
NFS_BIND_CODE(0x006ae320, nfs::car::ReadWheelProperty<nfs::car::SuspensionSpline, nfs::car::WheelProperty::Anchor>);
NFS_DIAGNOSTIC_CODE(0x006ae320, nfs::car::ReadWheelProperty<nfs::car::SuspensionSpline, nfs::car::WheelProperty::Anchor>);
NFS_BIND_CODE(0x006ae390, nfs::car::ReadWheelProperty<nfs::car::SuspensionSpline, nfs::car::WheelProperty::GroundNormal>);
NFS_DIAGNOSTIC_CODE(0x006ae390, nfs::car::ReadWheelProperty<nfs::car::SuspensionSpline, nfs::car::WheelProperty::GroundNormal>);
NFS_BIND_CODE(0x006ae3e0, nfs::car::ReadWheelProperty<nfs::car::SuspensionSpline, nfs::car::WheelProperty::SurfaceAttributes>);
NFS_DIAGNOSTIC_CODE(0x006ae3e0, nfs::car::ReadWheelProperty<nfs::car::SuspensionSpline, nfs::car::WheelProperty::SurfaceAttributes>);
NFS_BIND_CODE(0x006ae400, nfs::car::ReadWheelProperty<nfs::car::SuspensionSpline, nfs::car::WheelProperty::Velocity>);
NFS_DIAGNOSTIC_CODE(0x006ae400, nfs::car::ReadWheelProperty<nfs::car::SuspensionSpline, nfs::car::WheelProperty::Velocity>);

NFS_BIND_CODE(0x006ae350, nfs::car::ReadTireFloat<nfs::car::SuspensionSpline, nfs::car::SplineTireReadout::RoadHeight>);
NFS_DIAGNOSTIC_CODE(0x006ae350, nfs::car::ReadTireFloat<nfs::car::SuspensionSpline, nfs::car::SplineTireReadout::RoadHeight>);

NFS_BIND_CODE(0x006a95f0, nfs::car::ReadTireFloat<nfs::car::SuspensionRacer, nfs::car::RacerTireReadout::RoadHeight>);
NFS_DIAGNOSTIC_CODE(0x006a95f0, nfs::car::ReadTireFloat<nfs::car::SuspensionRacer, nfs::car::RacerTireReadout::RoadHeight>);

NFS_BIND_CODE(0x006ab020, nfs::car::ReadTireFloat<nfs::car::SuspensionTraffic, nfs::car::TrafficTireReadout::AngularVelocity>);
NFS_DIAGNOSTIC_CODE(0x006ab020, nfs::car::ReadTireFloat<nfs::car::SuspensionTraffic, nfs::car::TrafficTireReadout::AngularVelocity>);
NFS_BIND_CODE(0x006ab040, nfs::car::ReadTireFloat<nfs::car::SuspensionTraffic, nfs::car::TrafficTireReadout::Radius>);
NFS_DIAGNOSTIC_CODE(0x006ab040, nfs::car::ReadTireFloat<nfs::car::SuspensionTraffic, nfs::car::TrafficTireReadout::Radius>);
NFS_BIND_CODE(0x006ab060, nfs::car::ReadTireFloat<nfs::car::SuspensionTraffic, nfs::car::TrafficTireReadout::Load>);
NFS_DIAGNOSTIC_CODE(0x006ab060, nfs::car::ReadTireFloat<nfs::car::SuspensionTraffic, nfs::car::TrafficTireReadout::Load>);
NFS_BIND_CODE(0x006ab090, nfs::car::ReadTireFloat<nfs::car::SuspensionTraffic, nfs::car::TrafficTireReadout::State108>);
NFS_DIAGNOSTIC_CODE(0x006ab090, nfs::car::ReadTireFloat<nfs::car::SuspensionTraffic, nfs::car::TrafficTireReadout::State108>);
NFS_BIND_CODE(0x006ab0b0, nfs::car::ReadTireFloat<nfs::car::SuspensionTraffic, nfs::car::TrafficTireReadout::RollingResidual>);
NFS_DIAGNOSTIC_CODE(0x006ab0b0, nfs::car::ReadTireFloat<nfs::car::SuspensionTraffic, nfs::car::TrafficTireReadout::RollingResidual>);
NFS_BIND_CODE(0x006ab170, nfs::car::ReadTireFloat<nfs::car::SuspensionTraffic, nfs::car::TrafficTireReadout::RoadHeight>);
NFS_DIAGNOSTIC_CODE(0x006ab170, nfs::car::ReadTireFloat<nfs::car::SuspensionTraffic, nfs::car::TrafficTireReadout::RoadHeight>);
NFS_BIND_CODE(0x006ab190, nfs::car::ReadTireFloat<nfs::car::SuspensionTraffic, nfs::car::TrafficTireReadout::Compression>);
NFS_DIAGNOSTIC_CODE(0x006ab190, nfs::car::ReadTireFloat<nfs::car::SuspensionTraffic, nfs::car::TrafficTireReadout::Compression>);
NFS_BIND_CODE(0x006ab270, nfs::car::ReadTireFloat<nfs::car::SuspensionTraffic, nfs::car::TrafficTireReadout::StateFC>);
NFS_DIAGNOSTIC_CODE(0x006ab270, nfs::car::ReadTireFloat<nfs::car::SuspensionTraffic, nfs::car::TrafficTireReadout::StateFC>);

NFS_BIND_CODE(0x006ac1a0, nfs::car::ReadTireFloat<nfs::car::SuspensionSimple, nfs::car::SimpleTireReadout::State108>);
NFS_DIAGNOSTIC_CODE(0x006ac1a0, nfs::car::ReadTireFloat<nfs::car::SuspensionSimple, nfs::car::SimpleTireReadout::State108>);
NFS_BIND_CODE(0x006ac1c0, nfs::car::ReadTireFloat<nfs::car::SuspensionSimple, nfs::car::SimpleTireReadout::AngularVelocity>);
NFS_DIAGNOSTIC_CODE(0x006ac1c0, nfs::car::ReadTireFloat<nfs::car::SuspensionSimple, nfs::car::SimpleTireReadout::AngularVelocity>);
NFS_BIND_CODE(0x006ac1e0, nfs::car::ReadTireFloat<nfs::car::SuspensionSimple, nfs::car::SimpleTireReadout::Radius>);
NFS_DIAGNOSTIC_CODE(0x006ac1e0, nfs::car::ReadTireFloat<nfs::car::SuspensionSimple, nfs::car::SimpleTireReadout::Radius>);
NFS_BIND_CODE(0x006ac200, nfs::car::ReadTireFloat<nfs::car::SuspensionSimple, nfs::car::SimpleTireReadout::StateE8>);
NFS_DIAGNOSTIC_CODE(0x006ac200, nfs::car::ReadTireFloat<nfs::car::SuspensionSimple, nfs::car::SimpleTireReadout::StateE8>);
NFS_BIND_CODE(0x006ac220, nfs::car::ReadTireFloat<nfs::car::SuspensionSimple, nfs::car::SimpleTireReadout::State118>);
NFS_DIAGNOSTIC_CODE(0x006ac220, nfs::car::ReadTireFloat<nfs::car::SuspensionSimple, nfs::car::SimpleTireReadout::State118>);
NFS_BIND_CODE(0x006ac240, nfs::car::ReadTireFloat<nfs::car::SuspensionSimple, nfs::car::SimpleTireReadout::RollingResidual>);
NFS_DIAGNOSTIC_CODE(0x006ac240, nfs::car::ReadTireFloat<nfs::car::SuspensionSimple, nfs::car::SimpleTireReadout::RollingResidual>);
NFS_BIND_CODE(0x006ac260, nfs::car::ReadTireFloat<nfs::car::SuspensionSimple, nfs::car::SimpleTireReadout::StateEC>);
NFS_DIAGNOSTIC_CODE(0x006ac260, nfs::car::ReadTireFloat<nfs::car::SuspensionSimple, nfs::car::SimpleTireReadout::StateEC>);
NFS_BIND_CODE(0x006ac300, nfs::car::ReadTireFloat<nfs::car::SuspensionSimple, nfs::car::SimpleTireReadout::RoadHeight>);
NFS_DIAGNOSTIC_CODE(0x006ac300, nfs::car::ReadTireFloat<nfs::car::SuspensionSimple, nfs::car::SimpleTireReadout::RoadHeight>);
NFS_BIND_CODE(0x006ac320, nfs::car::ReadTireFloat<nfs::car::SuspensionSimple, nfs::car::SimpleTireReadout::Compression>);
NFS_DIAGNOSTIC_CODE(0x006ac320, nfs::car::ReadTireFloat<nfs::car::SuspensionSimple, nfs::car::SimpleTireReadout::Compression>);
NFS_BIND_CODE(0x006ac420, nfs::car::ReadTireFloat<nfs::car::SuspensionSimple, nfs::car::SimpleTireReadout::State100>);
NFS_DIAGNOSTIC_CODE(0x006ac420, nfs::car::ReadTireFloat<nfs::car::SuspensionSimple, nfs::car::SimpleTireReadout::State100>);

NFS_BIND_CODE(0x006ad270, nfs::car::ReadTireFloat<nfs::car::SuspensionTrailer, nfs::car::TrailerTireReadout::AngularVelocity>);
NFS_DIAGNOSTIC_CODE(0x006ad270, nfs::car::ReadTireFloat<nfs::car::SuspensionTrailer, nfs::car::TrailerTireReadout::AngularVelocity>);
NFS_BIND_CODE(0x006ad290, nfs::car::ReadTireFloat<nfs::car::SuspensionTrailer, nfs::car::TrailerTireReadout::Radius>);
NFS_DIAGNOSTIC_CODE(0x006ad290, nfs::car::ReadTireFloat<nfs::car::SuspensionTrailer, nfs::car::TrailerTireReadout::Radius>);
NFS_BIND_CODE(0x006ad2b0, nfs::car::ReadTireFloat<nfs::car::SuspensionTrailer, nfs::car::TrailerTireReadout::Load>);
NFS_DIAGNOSTIC_CODE(0x006ad2b0, nfs::car::ReadTireFloat<nfs::car::SuspensionTrailer, nfs::car::TrailerTireReadout::Load>);
NFS_BIND_CODE(0x006ad2e0, nfs::car::ReadTireFloat<nfs::car::SuspensionTrailer, nfs::car::TrailerTireReadout::RollingResidual>);
NFS_DIAGNOSTIC_CODE(0x006ad2e0, nfs::car::ReadTireFloat<nfs::car::SuspensionTrailer, nfs::car::TrailerTireReadout::RollingResidual>);
NFS_BIND_CODE(0x006ad300, nfs::car::ReadTireFloat<nfs::car::SuspensionTrailer, nfs::car::TrailerTireReadout::State104>);
NFS_DIAGNOSTIC_CODE(0x006ad300, nfs::car::ReadTireFloat<nfs::car::SuspensionTrailer, nfs::car::TrailerTireReadout::State104>);
NFS_BIND_CODE(0x006ad3c0, nfs::car::ReadTireFloat<nfs::car::SuspensionTrailer, nfs::car::TrailerTireReadout::RoadHeight>);
NFS_DIAGNOSTIC_CODE(0x006ad3c0, nfs::car::ReadTireFloat<nfs::car::SuspensionTrailer, nfs::car::TrailerTireReadout::RoadHeight>);
NFS_BIND_CODE(0x006ad3e0, nfs::car::ReadTireFloat<nfs::car::SuspensionTrailer, nfs::car::TrailerTireReadout::Compression>);
NFS_DIAGNOSTIC_CODE(0x006ad3e0, nfs::car::ReadTireFloat<nfs::car::SuspensionTrailer, nfs::car::TrailerTireReadout::Compression>);
