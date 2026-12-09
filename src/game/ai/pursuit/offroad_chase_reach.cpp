#if defined(__x86_64__)
#include "game/ai/pursuit/aiactionpursuitoffroad.h"
#include "game/ai/pursuit/offroad_pursuit_interfaces.h"
#include "game/world/roads/wroadnav.h"
#include "game/math/legacy/rawmath.h"
#include <bit>
#include <cstddef>

namespace nfs::ai {
namespace {
using Vector = offroad::Target;
using Query = void*(void*);
using Reply = unsigned(void*);
template<class Fn> Fn* Slot(void* object, unsigned legacyOffset) {
    auto* const table = *static_cast<void* const volatile*>(object);
    return reinterpret_cast<Fn*>(static_cast<void* const volatile*>(table)[legacyOffset / 4]);
}
math::Calculation Distance(const float* left, const float* right) {
    const float squared = math::WithPrecision([&]<class Real> {
        const Real x = Real(left[0]) - right[0];
        const Real y = Real(left[1]) - right[1];
        const Real z = Real(left[2]) - right[2];
        return static_cast<float>((z * z + y * y) + x * x);
    });
    return math::SquareRootRaw(squared);
}
// FCOMP admits both <= and unordered. Native callers consume the predicate;
// x87 status/address residue in EAX belongs only to the original entry ABI.
bool Admitted(math::Calculation distance, float limit) { return !(distance > limit); }
}
struct AIActionPursuitOffRoad::ReachProbe {
    Vector* target;
    float targetPosition[3];
    void* record;
    float distance;
    float ceiling;
};
void AIActionPursuitOffRoad::SnapshotChaseTarget(ReachProbe& probe) {
    void* const actor = vehicleAI;
    probe.target = static_cast<Vector*>(Slot<Query>(actor, 0x64)(actor));
    offroad::CopyVector(probe.targetPosition, probe.target->position);
    void* const body = rigidBody;
    const auto* const position = static_cast<const float*>(Slot<Query>(body, 0x20)(body));
    float snapshot[3];
    offroad::CopyVector(snapshot, position);
    const math::Calculation distance = Distance(snapshot, probe.targetPosition);
    probe.record = probe.target->motionOwner;
    probe.distance = static_cast<float>(distance);
}
bool AIActionPursuitOffRoad::CheckPositionReach(ReachProbe& probe) {
    probe.ceiling = 60.0f;
    if (probe.record != nullptr) {
        void* const found = findInterface(offroad::Registry(probe.record), 0x00403700u);
        if (found != nullptr) {
            void* const geometry = Slot<Query>(found, 0xb4)(found);
            const float* const position = static_cast<const world::WRoadNav*>(geometry)->position;
            const math::Calculation distance = Distance(probe.targetPosition, position);
            probe.ceiling = math::WithPrecision([&]<class Real> {
                return static_cast<float>(Real(distance) + 60.0f);
            });
        }
    }
    return Admitted(probe.distance, probe.ceiling);
}
bool AIActionPursuitOffRoad::CheckMotionReach(ReachProbe& probe) {
    // Geometry lookup may replace the target's record or the action's body.
    void* const record = probe.target->motionOwner;
    const float* targetMotion = nullptr;
    if (record != nullptr) {
        void* const motion = Slot<Query>(record, 0x54)(record);
        targetMotion = static_cast<const float*>(Slot<Query>(motion, 0x24)(motion));
    }
    void* const body = rigidBody;
    const auto* const bodyMotion = static_cast<const float*>(Slot<Query>(body, 0x24)(body));
    const float zero[3]{};
    return Admitted(Distance(record != nullptr ? targetMotion : zero, bodyMotion), 38.88889f);
}
unsigned AIActionPursuitOffRoad::ChaseReach() {
    ReachProbe probe;
    SnapshotChaseTarget(probe);
    if (!CheckPositionReach(probe) || !CheckMotionReach(probe)) return 0;
    void* const actor = vehicleAI;
    unsigned reply = Slot<Reply>(actor, 0x68)(actor);
    if (static_cast<unsigned char>(reply) == 0u) return reply;
    void* const again = vehicleAI;
    reply = Slot<Reply>(again, 0x4c)(again);
    return (reply & 0xffffff00u) | (static_cast<unsigned char>(reply) != 0u ? 1u : 0u);
}
unsigned ChaseReachEntry(AIActionPursuitOffRoad* self) { return self->ChaseReach(); }
}  // namespace nfs::ai
#else
#include "game/ai/pursuit/aiactionpursuitoffroad.h"
#include "game/math/vectors/vector_constant_operands.h"
#include "game/stl/algorithms/sortedmap.h"
#include "game/math/legacy/rawmath.h"
#include "core/hook.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
namespace {
constexpr float offroadChaseReachMargin = 60.0f;

using RawWord = unsigned __attribute__((may_alias));
using Query = void* NFS_THISCALL(void*);
using Reply = unsigned NFS_THISCALL(void*);
struct __attribute__((may_alias)) ReachVector {
    volatile unsigned x;
    volatile unsigned y;
    volatile unsigned z;
};
struct __attribute__((may_alias)) ReachTarget {
    unsigned char unk_00[0x10];
    ReachVector position;
    void* volatile record;
};
struct __attribute__((may_alias)) ReachOwner {
    unsigned unk_00;
    void* volatile registry;
};
static_assert(sizeof(ReachVector) == 12);
static_assert(offsetof(ReachTarget, position) == 0x10);
static_assert(offsetof(ReachTarget, record) == 0x1c);
static_assert(offsetof(ReachOwner, registry) == 4);
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    const auto* const table = reinterpret_cast<const volatile RawWord*>(
        *reinterpret_cast<const volatile RawWord*>(object));
    return reinterpret_cast<Fn*>(table[offset / 4]);
}
const volatile float& Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}
// Native stores all three source DWORDs before its first FP load.
void CopyVector(ReachVector& to, const ReachVector& from) {
    to.x = from.x;
    to.y = from.y;
    to.z = from.z;
}
template <class Coordinate>
unsigned SquaredDistance(const Coordinate& x, const Coordinate& y,
                         const Coordinate& z, const ReachVector& right) {
    unsigned squared;
    // Keep x/y/z differences wide; accumulate z*z+y*y, then x*x, and round
    // only the outgoing square-root argument. Source coordinates stay raw.
    asm volatile("flds %[lx]\n\tfsubs %[rx]\n\t"
        "flds %[ly]\n\tfsubs %[ry]\n\tflds %[lz]\n\tfsubs %[rz]\n\t"
        "fld %%st(0)\n\tfmul %%st(1),%%st(0)\n\t"
        "fld %%st(2)\n\tfmul %%st(3),%%st(0)\n\tfaddp %%st,%%st(1)\n\t"
        "fld %%st(3)\n\tfmul %%st(4),%%st(0)\n\tfaddp %%st,%%st(1)\n\t"
        "fstps %[squared]\n\tfstp %%st(0)\n\tfstp %%st(0)\n\tfstp %%st(0)"
        : [squared] "=m"(squared)
        : [lx] "m"(x), [ly] "m"(y), [lz] "m"(z),
          [rx] "m"(right.x), [ry] "m"(right.y), [rz] "m"(right.z)
        : "st", "st(1)", "st(2)", "st(3)", "st(4)", "memory");
    return squared;
}
long double Distance(const ReachVector& left, const ReachVector& right) {
    return math::SquareRootRaw(__builtin_bit_cast(float, SquaredDistance(left.x, left.y, left.z, right)));
}
unsigned Narrow(long double value) {
    unsigned word;
    asm volatile("fstps %0" : "=m"(word) : "t"(value) : "st", "memory");
    return word;
}
unsigned NarrowCeiling(long double distance) {
    unsigned word;
    asm volatile("fadds %[margin]\n\tfstps %[word]"
        : [word] "=m"(word)
        : "t"(distance), [margin] "m"(offroadChaseReachMargin)
        : "st", "memory");
    return word;
}
unsigned CompareStored(unsigned distance, unsigned ceiling, unsigned residue) {
    asm volatile("flds %[distance]\n\tfcomps %[ceiling]\n\tfnstsw %%ax"
        : "+a"(residue)
        : [distance] "m"(distance), [ceiling] "m"(ceiling)
        : "st", "cc", "memory");
    return residue;
}
unsigned CompareMotion(long double distance, unsigned residue) {
    asm volatile("fcomps %[limit]\n\tfnstsw %%ax"
        : "+a"(residue)
        : "t"(distance), [limit] "m"(Constant(NFS_AT(rdata_00891038)))
        : "st", "cc", "memory");
    return residue;
}
}  // namespace

struct AIActionPursuitOffRoad::ReachProbe {
    ReachTarget* target;
    ReachVector targetPosition;
    void* record;
    unsigned distance;
    unsigned ceiling;
    unsigned reply;
};

void AIActionPursuitOffRoad::SnapshotChaseTarget(ReachProbe& probe) {
    void* const actor = vehicleAI;
    probe.target = static_cast<ReachTarget*>(Slot<Query>(actor, 0x64)(actor));
    CopyVector(probe.targetPosition, probe.target->position);
    void* const body = rigidBody;
    const auto* const position = static_cast<const ReachVector*>(Slot<Query>(body, 0x20)(body));
    ReachVector snapshot;
    CopyVector(snapshot, *position);
    const long double distance = Distance(snapshot, probe.targetPosition);
    // The target record is sampled after FSQRT, before the distance FST32.
    probe.record = probe.target->record;
    probe.distance = Narrow(distance);
}

bool AIActionPursuitOffRoad::CheckPositionReach(ReachProbe& probe) {
    probe.ceiling = 0x42700000u;
    probe.reply = 0;
    if (probe.record != nullptr) {
        void* const found = stl::SortedFindValue8(
            static_cast<ReachOwner*>(probe.record)->registry, CodeAddress(0x00403700));
        if (found != nullptr) {
            void* const geometry = Slot<Query>(found, 0xb4)(found);
            const auto* const position = reinterpret_cast<const ReachVector*>(
                reinterpret_cast<unsigned>(geometry) + 0x98u);
            probe.ceiling = NarrowCeiling(Distance(probe.targetPosition, *position));
            // Native ADD EAX,98 precedes its EAX-preserving square-root leaf.
            probe.reply = reinterpret_cast<unsigned>(position);
        }
    }
    probe.reply = CompareStored(probe.distance, probe.ceiling, probe.reply);
    return (probe.reply & 0x4100u) != 0;
}

bool AIActionPursuitOffRoad::CheckMotionReach(ReachProbe& probe) {
    // The preceding Find/geometry callbacks can replace this target's record.
    void* const record = probe.target->record;
    const ReachVector* targetMotion = nullptr;
    if (record != nullptr) {
        void* const motion = Slot<Query>(record, 0x54)(record);
        targetMotion = static_cast<const ReachVector*>(Slot<Query>(motion, 0x24)(motion));
    }
    void* const body = rigidBody;
    const auto* const bodyMotion = static_cast<const ReachVector*>(Slot<Query>(body, 0x24)(body));
    // This third FSQRT is compared wide; it has no binary32 result spill.
    const long double distance = record != nullptr ? Distance(*targetMotion, *bodyMotion) :
        math::SquareRootRaw(__builtin_bit_cast(float, SquaredDistance(
            math::ZeroVectorOperand<0>(), math::ZeroVectorOperand<1>(),
            math::ZeroVectorOperand<2>(), *bodyMotion)));
    probe.reply = CompareMotion(distance,
                                reinterpret_cast<unsigned>(bodyMotion));
    return (probe.reply & 0x4100u) != 0;
}

unsigned AIActionPursuitOffRoad::ChaseReach() {
    ReachProbe probe;
    SnapshotChaseTarget(probe);
    if (!CheckPositionReach(probe)) return probe.reply & 0xffffff00u;
    if (!CheckMotionReach(probe)) return probe.reply & 0xffffff00u;
    void* const actor = vehicleAI;
    unsigned reply = Slot<Reply>(actor, 0x68)(actor);
    if (static_cast<unsigned char>(reply) == 0) return reply;
    // The first actor callback may replace the action's interface.
    void* const again = vehicleAI;
    reply = Slot<Reply>(again, 0x4c)(again);
    return (reply & 0xffffff00u) | (static_cast<unsigned char>(reply) != 0 ? 1u : 0u);
}

unsigned __attribute__((force_align_arg_pointer)) NFS_THISCALL ChaseReachEntry(AIActionPursuitOffRoad* self) {
    return self->ChaseReach();
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x00411fe0, nfs::ai::ChaseReachEntry);
NFS_DIAGNOSTIC_CODE(0x00411fe0, nfs::ai::ChaseReachEntry);
#endif
