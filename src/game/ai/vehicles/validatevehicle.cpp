#include "core/field.h"
#include "game/math/sampling/sample_table.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
long double Sim_DistanceToCamera(const void* point);
}  // namespace nfs::attrib
namespace nfs::math {
long double NFS_THISCALL TableGetValue_6533b0(const void* self, float key);
}  // namespace nfs::math
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl



// ValidateVehicle, zAI.obj.

namespace nfs::ai {
namespace {
constexpr float retentionDistanceSamples[]{
    130.0f, 120.0f, 110.0f, 100.0f, 90.0f, 80.0f, 70.0f, 60.0f, 55.0f, 45.0f, 40.0f,
};
constexpr float retentionSpeedSamples[]{
    12.0f, 10.0f, 9.0f, 8.0f, 7.0f, 6.5f, 6.0f, 5.5f, 5.0f, 4.5f, 4.0f,
};
constexpr math::SampleTable retentionDistance{11, 0.0f, 1.0f, 10.0f, retentionDistanceSamples};
constexpr math::SampleTable retentionSpeed{11, 0.0f, 1.0f, 10.0f, retentionSpeedSamples};

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace
// 0x00410B00 (AITrafficManager::ValidateVehicle in the reference map).
// Thiscall (self, vehicle, level), `ret 0x8`, answers a byte; called from
// the manager's update and from itself. No vehicle answers false. When the
// vehicle's slot 0xC4 byte is clear, both retention limits are sampled at
// the current level and stored narrowed; a speed (slot 0x60)
// not above the first, or a camera distance of the vehicle's position (slot
// 0x0C, 0x006ED550) not above the second, answers true -- both tests are
// mask 0x41 with `jne`, so a NaN answers true as well. Past that the
// vehicle counts as held. The object its list +0x04 hands out for interface
// 0x004040D0 (slot 0x04) is validated in turn, and a true answer there is
// true here. Otherwise the vehicle's slot 0x04 object is asked (slot 0x80)
// for a record, none answering false, and the record's slot 0x48 visits a
// stack probe (table 0x00890C10, byte cleared): the answer is the byte at
// +0x04 of what that returns. The EH frame only covers the probe.
using ValidateFlagFn = unsigned char NFS_THISCALL(void* self);
using ValidateTableFn = long double NFS_THISCALL(const void* table,
                                                 float key);
using ValidateSpeedFn = long double NFS_THISCALL(void* self);
using ValidatePlaceFn = const void* NFS_THISCALL(void* self);
using ValidateDistanceFn = long double(const void* point);
using ValidateFindFn = void* NFS_THISCALL(void* list, unsigned key);
using ValidateObjectFn = void* NFS_THISCALL(void* self);
using ValidateSelfFn = bool NFS_THISCALL(void* self, void* vehicle,
                                         float level);
using ValidateVisitFn = void* NFS_THISCALL(void* self, void* probe);

bool NFS_THISCALL ValidateVehicle_410b00(void* self, void* vehicle,
                                         float level) {
    if (vehicle == nullptr) {
        return false;
    }
    if (Slot<ValidateFlagFn>(vehicle, 0xc4)(vehicle) == 0u) {
        volatile float fastest = static_cast<float>(
            ::nfs::Named<ValidateTableFn>(&::nfs::math::TableGetValue_6533b0)(
                &retentionSpeed, level));
        volatile float farthest = static_cast<float>(
            ::nfs::Named<ValidateTableFn>(&::nfs::math::TableGetValue_6533b0)(
                &retentionDistance, level));
        const float speed_bound = fastest;
        if (!(Slot<ValidateSpeedFn>(vehicle, 0x60)(vehicle) > speed_bound)) {
            return true;
        }
        const void* const place =
            Slot<ValidatePlaceFn>(vehicle, 0xc)(vehicle);
        const long double distance =
            ::nfs::Named<ValidateDistanceFn>(&::nfs::attrib::Sim_DistanceToCamera)(place);
        const float distance_bound = farthest;
        if (!(distance > distance_bound)) {
            return true;
        }
    }
    void* const found = ::nfs::Named<ValidateFindFn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(vehicle, 0x4), CodeAddress(0x004040d0u));
    if (found != nullptr) {
        void* const inner = Slot<ValidateObjectFn>(found, 0x4)(found);
        if (inner != nullptr &&
            ::nfs::Named<ValidateSelfFn>(&::nfs::ai::ValidateVehicle_410b00)(self, inner, level)) {
            return true;
        }
    }
    void* const owner = Slot<ValidateObjectFn>(vehicle, 0x4)(vehicle);
    void* const record = Slot<ValidateObjectFn>(owner, 0x80)(owner);
    if (record == nullptr) {
        return false;
    }
    alignas(4) unsigned char probe[8];
    At<unsigned>(probe, 0x0) = NFS_AT(vehicleQueryInterfaceTables);
    At<unsigned char>(probe, 0x4) = 0u;
    void* const visited = Slot<ValidateVisitFn>(record, 0x48)(record, probe);
    return At<unsigned char>(visited, 0x4) != 0u;
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00410b00, nfs::ai::ValidateVehicle_410b00);
NFS_DIAGNOSTIC_CODE(0x00410b00, nfs::ai::ValidateVehicle_410b00);
