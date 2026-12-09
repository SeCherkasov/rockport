#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

// Contiguous stock address points shared by registration and physics code.
// Named views preserve the interior locations and the original pointer order.
using WorldVehicleDrawDispatch = NfsCodePtr[15];
using PhysicsObjectAndCinematicDispatch = NfsCodePtr[11];
using VehicleAndPhysicsDispatch = NfsCodePtr[285];

struct RigidBodyRegistrationDispatchStorage {
    NfsCodePtr entries[49];
    std::uint8_t reserved[4];
};

static_assert(sizeof(WorldVehicleDrawDispatch) == 0x3c);
static_assert(sizeof(PhysicsObjectAndCinematicDispatch) == 0x2c);
static_assert(sizeof(VehicleAndPhysicsDispatch) == 0x474);
static_assert(sizeof(RigidBodyRegistrationDispatchStorage) == 0xc8);
static_assert(offsetof(RigidBodyRegistrationDispatchStorage, reserved) == 0xc4);

namespace raw {
extern unsigned char sceneryObjectRegistrationDispatch[] __asm__("sceneryObjectRegistrationDispatch");
extern unsigned char vehiclePartDrawRegistrationDispatch[] __asm__("vehiclePartDrawRegistrationDispatch");
extern unsigned char vehicleDrawOwnerRegistrationDispatch[] __asm__("vehicleDrawOwnerRegistrationDispatch");
extern unsigned char physicsObjectRegistrationDispatch[] __asm__("physicsObjectRegistrationDispatch");
extern unsigned char physicsObjectSecondaryDispatch[] __asm__("physicsObjectSecondaryDispatch");
extern unsigned char cinematicEnrollmentDispatch[] __asm__("cinematicEnrollmentDispatch");
extern unsigned char sceneryPhysicsMember34Dispatch[] __asm__("sceneryPhysicsMember34Dispatch");
extern unsigned char sceneryPhysicsMember2CDispatch[] __asm__("sceneryPhysicsMember2CDispatch");
extern unsigned char sceneryPhysicsMember08Dispatch[] __asm__("sceneryPhysicsMember08Dispatch");
extern unsigned char sceneryPhysicsPrimaryDispatch[] __asm__("sceneryPhysicsPrimaryDispatch");
extern unsigned char vehicleEntryListPolicyDispatch[] __asm__("vehicleEntryListPolicyDispatch");
extern unsigned char physicsBoundRegistrationDispatch[] __asm__("physicsBoundRegistrationDispatch");
extern unsigned char explosionPhysicsRegistrationDispatch[] __asm__("explosionPhysicsRegistrationDispatch");
extern unsigned char vehicleIndexRegistrationDispatch[] __asm__("vehicleIndexRegistrationDispatch");
extern unsigned char smackablePhysicsRegistrationDispatch[] __asm__("smackablePhysicsRegistrationDispatch");
extern unsigned char vehicleBudgetCandidateVectorDispatch[] __asm__("vehicleBudgetCandidateVectorDispatch");
extern unsigned char rigidBodyCollisionRegistrationDispatch[] __asm__("rigidBodyCollisionRegistrationDispatch");
extern unsigned char simpleBodySecondaryDispatch[] __asm__("simpleBodySecondaryDispatch");
}  // namespace raw

namespace at {
inline constexpr unsigned sceneryObjectRegistrationDispatch = 0x008a93a0u;
inline constexpr unsigned vehiclePartDrawRegistrationDispatch = 0x008a93b8u;
inline constexpr unsigned vehicleDrawOwnerRegistrationDispatch = 0x008a93c0u;
inline constexpr unsigned physicsObjectRegistrationDispatch = 0x008a93ecu;
inline constexpr unsigned physicsObjectSecondaryDispatch = 0x008a93f4u;
inline constexpr unsigned cinematicEnrollmentDispatch = 0x008a9410u;
inline constexpr unsigned sceneryPhysicsMember34Dispatch = 0x008a9dd8u;
inline constexpr unsigned sceneryPhysicsMember2CDispatch = 0x008a9e58u;
inline constexpr unsigned sceneryPhysicsMember08Dispatch = 0x008a9e74u;
inline constexpr unsigned sceneryPhysicsPrimaryDispatch = 0x008a9e7cu;
inline constexpr unsigned vehicleEntryListPolicyDispatch = 0x008aa038u;
inline constexpr unsigned physicsBoundRegistrationDispatch = 0x008aa098u;
inline constexpr unsigned explosionPhysicsRegistrationDispatch = 0x008aa128u;
inline constexpr unsigned vehicleIndexRegistrationDispatch = 0x008aa150u;
inline constexpr unsigned smackablePhysicsRegistrationDispatch = 0x008aa22cu;
inline constexpr unsigned vehicleBudgetCandidateVectorDispatch = 0x008aa234u;
inline constexpr unsigned rigidBodyCollisionRegistrationDispatch = 0x008ac148u;
inline constexpr unsigned simpleBodySecondaryDispatch = 0x008ac1f0u;
}  // namespace at

}  // namespace nfs::copy
