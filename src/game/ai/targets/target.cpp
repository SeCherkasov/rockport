#include "game/ai/targets/target_registry.h"
#include "game/math/vectors/vector_constants.h"
#include "game/runtime/exit_registry.h"
#include "core/hook.h"

#include "game/math/legacy/rawmath.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep06 {
long double Distance_4100a0(const float*, const float*);
}

namespace nfs::ai {
namespace detail {
constinit containers::IntrusiveObjectList targetRegistry{};
}  // namespace detail

namespace {
using Word = unsigned __attribute__((may_alias));

struct __attribute__((may_alias)) TargetObjectTable {
    void* unknown00[0x54 / 4];
    using Motion = void* NFS_THISCALL(void*);
    Motion* motion;
    void* unknown58[2];
    using Position = const float* NFS_THISCALL(void*);
    Position* position;
};
struct __attribute__((may_alias)) TargetMotionTable {
    void* unknown00[0x24 / 4];
    using Velocity = const float* NFS_THISCALL(void*);
    Velocity* velocity;
    void* unknown28[2];
    using Speed = long double NFS_THISCALL(void*);
    Speed* speed;
    using WriteVelocity = void NFS_THISCALL(void*, void*);
    WriteVelocity* writeVelocity;
};
static_assert(offsetof(TargetObjectTable, motion) == 0x54);
static_assert(offsetof(TargetObjectTable, position) == 0x60);
static_assert(offsetof(TargetMotionTable, velocity) == 0x24);
static_assert(offsetof(TargetMotionTable, speed) == 0x30);
static_assert(offsetof(TargetMotionTable, writeVelocity) == 0x34);

template<class Table> const volatile Table* Callbacks(void* object) {
    return reinterpret_cast<const volatile Table*>(
        *reinterpret_cast<const volatile Word*>(object));
}
void CopyVector(TargetVector& destination, const void* source) {
    const auto* const words = static_cast<const volatile Word*>(source);
    // Each source word is loaded only after the preceding destination store.
    for (unsigned index = 0; index != 3; ++index)
        destination.words[index] = words[index];
}
void ClearVector(TargetVector& destination) {
    destination.words[0] = ::nfs::math::vectorConstants.ReadZeroVectorBits(0);
    destination.words[1] = ::nfs::math::vectorConstants.ReadZeroVectorBits(1);
    destination.words[2] = ::nfs::math::vectorConstants.ReadZeroVectorBits(2);
}
__attribute__((force_align_arg_pointer, no_icf, optimize("no-optimize-sibling-calls")))
containers::RingLinks* NFS_THISCALL DrainTargets(void* storage) {
    return static_cast<containers::IntrusiveObjectList*>(storage)->Clear();
}
void ReleaseTargets() { DrainTargets(&TargetRegistry()); }
int InitializeTargets() {
    containers::RingLinks::InitializeSentinel(&TargetRegistry().head);
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseTargets);
}

bool IsRegisteredVehicle(void* vehicle) {
    const unsigned first = *reinterpret_cast<const volatile Word*>(
        NFS_AT(data_0090D660, offsetof(copy::Data_0090D660, field_04)));
    const unsigned count = *reinterpret_cast<const volatile Word*>(
        NFS_AT(data_0090D660, offsetof(copy::Data_0090D660, field_0C)));
    const unsigned end = first + count * 4u;
    for (unsigned cursor = first; cursor != end; cursor += 4u) {
        if (*reinterpret_cast<void* const volatile*>(cursor) == vehicle) return true;
    }
    return false;
}
}  // namespace

void AITarget::Clear() {
    active = 0;
    vehicle = nullptr;
    ClearVector(position);
    ClearVector(velocity);
    distanceBits = 0;
    ClearVector(direction);
}

long double AITarget::GetSpeed() const {
    void* const target = vehicle;
    if (target == nullptr)
        return *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero));
    void* const motion = Callbacks<TargetObjectTable>(target)->motion(target);
    return Callbacks<TargetMotionTable>(motion)->speed(motion);
}

const float* AITarget::GetLinearVelocity() const {
    void* const target = vehicle;
    if (target == nullptr) return ::nfs::math::vectorConstants.zeroVector;
    void* const motion = Callbacks<TargetObjectTable>(target)->motion(target);
    return Callbacks<TargetMotionTable>(motion)->velocity(motion);
}

void AITarget::UpdateTrackedVehicle() {
    void* const target = vehicle;
    if (target == nullptr) return;
    const float* const current = Callbacks<TargetObjectTable>(target)->position(target);
    CopyVector(position, current);
    // The position callback can replace the tracked vehicle.
    void* const fresh = vehicle;
    void* const motion = Callbacks<TargetObjectTable>(fresh)->motion(fresh);
    Callbacks<TargetMotionTable>(motion)->writeVelocity(motion, &velocity);
}

void AITarget::UpdateSeekerDistance() {
    void* const current = seeker;
    if (current == nullptr) return;
    const float* const from = Callbacks<TargetObjectTable>(current)->position(current);
    distance = static_cast<float>(sweep06::Distance_4100a0(from, position.components));
    // Distance computation can change the seeker, so fetch it again.
    void* const fresh = seeker;
    const float* const origin = Callbacks<TargetObjectTable>(fresh)->position(fresh);
    for (unsigned index = 0; index != 3; ++index) {
        const long double coordinate =
            static_cast<const volatile TargetVector*>(&position)->components[index];
        const long double from = static_cast<const volatile float*>(origin)[index];
        static_cast<volatile TargetVector*>(&direction)->components[index] =
            static_cast<float>(coordinate - from);
    }
    math::NormaliseIntoGated(direction.components, direction.components);
}

void AITarget::Track() {
    if (active == 0) return;
    UpdateTrackedVehicle();
    UpdateSeekerDistance();
}

void AITarget::TrackAll() {
    auto* const head = &TargetRegistry().head;
    void* link = static_cast<volatile containers::RingLinks*>(head)->next;
    while (link != head) {
        AITarget* const target = TargetFromRegistryLink(link);
        target->Track();
        link = target->next;
    }
}

void AITarget::TrackFor(void* vehicle) { TrackForArgument(vehicle); }

void AITarget::TrackForArgument(void* const& argument) {
    auto* const head = &TargetRegistry().head;
    void* link = static_cast<volatile containers::RingLinks*>(head)->next;
    void* const captured = static_cast<void* const volatile&>(argument);
    while (link != head) {
        AITarget* const target = TargetFromRegistryLink(link);
        if (target->vehicle == captured || target->seeker == captured) target->Track();
        link = target->next;
    }
}

void AITarget::AcquireVehicle(void* vehicle) { AcquireVehicleArgument(vehicle); }

void AITarget::AcquireVehicleArgument(void* const& argument) {
    void* const previous = vehicle;
    void* const requested = static_cast<void* const volatile&>(argument);
    if (requested == previous) return;
    Clear();
    if (!IsRegisteredVehicle(requested)) return;
    vehicle = requested;
    active = 1;
    Track();
}

void AITarget::AcquirePoint(const unsigned* point) { AcquirePointArgument(point); }

void AITarget::AcquirePointArgument(const unsigned* const& argument) {
    Clear();
    const unsigned* const point = static_cast<const unsigned* const volatile&>(argument);
    vehicle = nullptr;
    CopyVector(position, point);
    ClearVector(velocity);
    active = 1;
    Track();
}

void AITarget::AcquireMovingPoint(const unsigned* point, const unsigned* velocity) {
    AcquireMovingPointArguments(point, velocity);
}

void AITarget::AcquireMovingPointArguments(const unsigned* const& pointArgument,
                                         const unsigned* const& velocityArgument) {
    Clear();
    const unsigned* const motion =
        static_cast<const unsigned* const volatile&>(velocityArgument);
    vehicle = nullptr;
    CopyVector(velocity, motion);
    const unsigned* const point =
        static_cast<const unsigned* const volatile&>(pointArgument);
    CopyVector(position, point);
    active = 1;
    Track();
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x0041b3b0, nfs::ai::DrainTargets);
NFS_DIAGNOSTIC_CODE(0x0041b3b0, nfs::ai::DrainTargets);
NFS_BIND_CODE(0x00884400, nfs::ai::InitializeTargets);
NFS_DIAGNOSTIC_CODE(0x00884400, nfs::ai::InitializeTargets);
