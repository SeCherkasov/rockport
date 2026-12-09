#pragma once

#include "core/original_data/copy.h"
#include "core/original_data/location.h"

namespace nfs::copy::raw {

extern unsigned char drawVehiclePartTables[] __asm__("drawVehiclePartTables");
extern unsigned char vehicleSoundSetupTables[] __asm__("vehicleSoundSetupTables");
extern unsigned char rigidBodyArticulationTable[] __asm__("rigidBodyArticulationTable");

}  // namespace nfs::copy::raw

namespace nfs::car {

// Stock constructor and destructor install these six address points in the
// same order at 0x00693624 and 0x006B0328.
struct DrawVehiclePartTables {
    NfsCodePtr registration[2];
    NfsCodePtr enrollment[2];
    NfsCodePtr model[32];
    NfsCodePtr attachments[7];
    NfsCodePtr tasks[2];
    NfsCodePtr primary[7];
};

static_assert(sizeof(DrawVehiclePartTables) == 0xd0);
static_assert(offsetof(DrawVehiclePartTables, registration) == 0);
static_assert(offsetof(DrawVehiclePartTables, enrollment) == 0x8);
static_assert(offsetof(DrawVehiclePartTables, model) == 0x10);
static_assert(offsetof(DrawVehiclePartTables, attachments) == 0x90);
static_assert(offsetof(DrawVehiclePartTables, tasks) == 0xac);
static_assert(offsetof(DrawVehiclePartTables, primary) == 0xb4);

// SoundCar and SoundHeli use these packet and listener tables during setup.
struct VehicleSoundSetupTables {
    NfsCodePtr carServicePacket[6];
    NfsCodePtr heliServicePacket[6];
    NfsCodePtr primaryListener[2];
    NfsCodePtr secondaryListener[2];
};

static_assert(sizeof(VehicleSoundSetupTables) == 0x40);
static_assert(offsetof(VehicleSoundSetupTables, carServicePacket) == 0);
static_assert(offsetof(VehicleSoundSetupTables, heliServicePacket) == 0x18);
static_assert(offsetof(VehicleSoundSetupTables, primaryListener) == 0x30);
static_assert(offsetof(VehicleSoundSetupTables, secondaryListener) == 0x38);

template <unsigned Offset>
using DrawVehiclePartTable = copy::Location<copy::raw::drawVehiclePartTables,
                                            Offset, 0x008ab250u + Offset>;
template <unsigned Offset>
using VehicleSoundSetupTable = copy::Location<copy::raw::vehicleSoundSetupTables,
                                             Offset, 0x008ab320u + Offset>;

inline constexpr DrawVehiclePartTable<offsetof(DrawVehiclePartTables, registration)> kDrawPartRegistration{};
inline constexpr DrawVehiclePartTable<offsetof(DrawVehiclePartTables, enrollment)> kDrawPartEnrollment{};
inline constexpr DrawVehiclePartTable<offsetof(DrawVehiclePartTables, model)> kDrawPartModel{};
inline constexpr DrawVehiclePartTable<offsetof(DrawVehiclePartTables, attachments)> kDrawPartAttachments{};
inline constexpr DrawVehiclePartTable<offsetof(DrawVehiclePartTables, tasks)> kDrawPartTasks{};
inline constexpr DrawVehiclePartTable<offsetof(DrawVehiclePartTables, primary)> kDrawPartPrimary{};

inline constexpr VehicleSoundSetupTable<offsetof(VehicleSoundSetupTables, carServicePacket)> kSoundCarServicePacket{};
inline constexpr VehicleSoundSetupTable<offsetof(VehicleSoundSetupTables, heliServicePacket)> kSoundHeliServicePacket{};
inline constexpr VehicleSoundSetupTable<offsetof(VehicleSoundSetupTables, primaryListener)> kSoundPrimaryListener{};
inline constexpr VehicleSoundSetupTable<offsetof(VehicleSoundSetupTables, secondaryListener)> kSoundSecondaryListener{};

inline constexpr copy::Location<copy::raw::rigidBodyArticulationTable, 0, 0x008ab360u>
    kRigidBodyArticulationTable{};

}  // namespace nfs::car
