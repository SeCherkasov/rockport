#include "game/car/powertrain/engine_drivetrain.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::car {
}  // namespace nfs::car



// GetBoostedTorque, zPhysicsBehaviors.obj.

namespace nfs::car {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00693230, 74 bytes. Boosted torque: Physics::Info::Torque (0x00672FE0,
// cdecl, two words, st(0) answer) of the info at +0xD8 at the argument,
// rounded (fstp), times the sum of Physics::Info::InductionBoost
// (0x0066BCC0, cdecl, six words: +0xD8, +0x114, the argument, 1.0f, 0, 0)
// and the float at 0x0089096C, times the float at 0x008A938C, left wide.
// thiscall, `ret 0x4`.
using Torque693230Fn = long double(void* info, unsigned rpm);

long double NFS_THISCALL GetBoostedTorque_693230(void* self, unsigned rpm) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    volatile float torque = ::nfs::CodeAt<Torque693230Fn>(0x00672fe0u)(at + 0xd8,
                                                                rpm);
    const long double boost = ::nfs::car::EngineTuning::Boost({
        reinterpret_cast<unsigned>(at + 0xd8),
        reinterpret_cast<unsigned>(at + 0x114), rpm, 0x3f800000u, 0, 0});
    const long double sum = boost + NFS_OBJ(sharedUnitAndBaseInterface, .unity);
    const long double scaled = sum * torque;
    return scaled * NFS_OBJ(rdata_008A938C);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00693230, nfs::car::GetBoostedTorque_693230);
NFS_DIAGNOSTIC_CODE(0x00693230, nfs::car::GetBoostedTorque_693230);
