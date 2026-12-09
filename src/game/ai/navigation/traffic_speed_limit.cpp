#include "core/original_data/shared/shared_float_operands.h"
#include "game/ai/navigation/traffic_speed_limit.h"
#include "game/world/roads/road_network_publication.h"
#include "game/ai/navigation/aiactiontraffic.h"
#include "game/ai/navigation/traffic_action_interfaces.h"
#include "game/world/roads/wroadnav.h"
#include "game/math/legacy/table.h"
#include "game/math/sampling/sample_table.h"
#include "core/x87.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::sweep06 { long double Distance_4100a0(const float*, const float*); }
namespace nfs::math {
float LargerThenCapped(float left, float right, float cap);
float Smaller(float left, float right);
}
namespace nfs::ai {
int NFS_THISCALL GetSegmentNumTrafficLanes_76dd30(void*, const void*);

namespace {
// The original stores a third word after the two samples used by this table.
constinit float followingGapSamples[] = {3.0f, 50.0f, 85.0f};
constinit math::SampleTable followingGapTable{2, 0.0f, 80.0f, 0.0125f, followingGapSamples};

const math::SampleTable& FollowingGapTable() { return followingGapTable; }

using Query = void* NFS_THISCALL(void*);
using Point = const float* NFS_THISCALL(void*);
using Scalar = long double NFS_THISCALL(void*);
struct VehicleTable { void* unknown00[18]; Query* navigator; };
struct FollowingTable {
    void* unknown00[5]; Scalar* clearance; Scalar* speed;
    void* unknown1c; Point* position; Point* heading;
};
static_assert(offsetof(VehicleTable, navigator) == 0x48);
static_assert(offsetof(FollowingTable, clearance) == 0x14);
static_assert(offsetof(FollowingTable, speed) == 0x18);
static_assert(offsetof(FollowingTable, position) == 0x20);
static_assert(offsetof(FollowingTable, heading) == 0x24);
static_assert(offsetof(world::WRoadNav, occlusionApex) == 0x158);

template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
float Narrow(long double value) {
    float result;
    asm volatile("fstps %0" : "=m"(result) : "t"(value) : "st", "memory");
    return result;
}
long double Absolute(long double value) {
    long double result;
    asm volatile("fabs" : "=t"(result) : "0"(value));
    return result;
}
unsigned short Compare(long double first, long double second) {
    unsigned short status;
    asm volatile("fcompp\n\tfnstsw %%ax" : "=a"(status)
        : "t"(first), "u"(second) : "st", "st(1)", "cc", "memory");
    return status;
}
bool Greater(long double first, long double second) {
    return (Compare(first, second) & 0x4100u) == 0;
}
bool Less(long double first, long double second) {
    return (Compare(first, second) & 0x0500u) == 0x0100u;
}
} // namespace

struct TrafficSpeedLimit::Limit {
    world::WRoadNav* navigator;
    bool crossing;
    bool skipMiddle;
    float base;
    float answer;
};

bool TrafficSpeedLimit::ReadRoadLimit(Limit& limit) {
    void* vehicle = action_.vehicle;
    auto* asked = static_cast<volatile world::WRoadNav*>(
        traffic::TableOf<VehicleTable>(vehicle).navigator(vehicle));
    if (asked->field_2c0 != 0) return false;

    // The first getter was only a gate; native asks the vehicle again.
    vehicle = action_.vehicle;
    limit.navigator = static_cast<world::WRoadNav*>(
        traffic::TableOf<VehicleTable>(vehicle).navigator(vehicle));
    void* actor = action_.actor;
    const unsigned segments = ::nfs::world::VolatileRoadNetwork().segments;
    void* network = reinterpret_cast<void*>(::nfs::world::VolatileRoadNetwork().bookkeeping);
    const int segmentIndex = static_cast<volatile world::WRoadNav*>(limit.navigator)->segmentIndex;
    // The native IMUL22/ADD wraps as a 32-bit byte address, including negative indices.
    const void* segment = reinterpret_cast<const void*>(segments +
        static_cast<unsigned>(segmentIndex) * 0x16u);
    limit.crossing = traffic::TableOf<traffic::ActorTable>(actor).mode(actor) == 2;
    const int lanes = GetSegmentNumTrafficLanes_76dd30(network, segment);
    const long double selected = lanes >= 4 ? action_.maximumSpeed : action_.minimumSpeed;
    limit.skipMiddle = action_.overrideSpeed != 0;
    asm volatile("fsts %0\n\tfstps %1"
        : "=m"(limit.base), "=m"(limit.answer) : "t"(selected) : "st", "memory");
    return true;
}

void TrafficSpeedLimit::LimitForCurvature(Limit& limit) {
    void* following = action_.navigator;
    const FollowingTable* table = &traffic::TableOf<FollowingTable>(following);
    void* vehicle = action_.vehicle;
    // Both returned vectors and this vehicle are held across the intervening getters.
    const float* heading = table->heading(following);
    const float* point = traffic::TableOf<FollowingTable>(following).position(following);
    void* navigator = traffic::TableOf<VehicleTable>(vehicle).navigator(vehicle);
    float curvature = Narrow(world::WRoadNav::CookieTrailCurvature(
        static_cast<world::WRoadNav*>(navigator), point, heading));
    const long double grip = static_cast<long double>(
        limit.crossing ? Global<const float>(NFS_AT(rdata_00890624))
                       : Global<const float>(NFS_AT(rdata_0089062C))) *
        Global<const float>(NFS_AT(rdata_00890D58));
    const long double floor = grip /
        (static_cast<long double>(limit.base) * limit.base);
    curvature = Narrow(Absolute(curvature));
    // Native floor selection uses ordered greater; unordered takes curvature.
    const long double bend = Greater(floor, curvature) ? floor : curvature;
    const long double cornering = SquareRoot(grip / bend);
    // Unlike the floor gate this takes the cap for unordered, too.
    if (!Less(limit.base, cornering)) limit.answer = Narrow(cornering);
}

void TrafficSpeedLimit::LimitForFollowing(Limit& limit) {
    volatile world::WRoadNav& navigator = *limit.navigator;
    if (navigator.trailEnabled == 0 || navigator.occlusion[1] == nullptr || navigator.field_60 != 0)
        return;

    void* following = action_.navigator;
    float speed = Narrow(traffic::TableOf<FollowingTable>(following).speed(following));
    if (action_.specialDriver != 0) speed = Narrow(static_cast<long double>(speed) + speed);
    following = action_.navigator;
    const long double clearance = traffic::TableOf<FollowingTable>(following).clearance(following);
    following = action_.navigator;
    const FollowingTable* table = &traffic::TableOf<FollowingTable>(following);
    const float room = Narrow(clearance + clearance);
    const float* point = table->position(following);
    const long double gapWide = sweep06::Distance_4100a0(limit.navigator->occlusionApex, point) - room;
    const float gap = Greater(gapWide, Global<const float>(NFS_AT(sharedFloatZero)))
        ? Narrow(gapWide) : 0.0f;

    const long double scaled = static_cast<long double>(speed) *
        Global<const float>(NFS_AT(sharedFloat5eMinus4));
    const float one = Global<const float>(NFS_AT(sharedUnitAndBaseInterface));
    const long double sample = Greater(scaled, one) ? scaled : one;
    // Read the actual ceiling only now, after all preceding component callbacks.
    const float key = Narrow(sample * ceiling_);
    const long double desiredGap = math::TableGetValue_6533b0(&FollowingGapTable(), key);
    if (!Less(gap, desiredGap)) return;

    // +64 is a binary32 coefficient, not the declared opaque unsigned word.
    using AliasFloat = float __attribute__((may_alias));
    const volatile AliasFloat& coefficient = *reinterpret_cast<const volatile AliasFloat*>(
        &limit.navigator->unk_64);
    const long double ratio = static_cast<long double>(coefficient) / desiredGap;
    const float ceiling = ceiling_;
    const float answer = limit.answer;
    const float candidate = Narrow(ratio * gap);
    const float capped = math::LargerThenCapped(candidate, 0.0f, answer);
    limit.answer = Narrow(math::Smaller(capped, ceiling));
}

void TrafficSpeedLimit::ApplyAccelerationBound(Limit& limit) {
    if (limit.crossing) return;
    const long double bonus = bonus_;
    const long double bound = (bonus + bonus) + ceiling_;
    if (!Less(limit.answer, bound)) limit.answer = Narrow(bound);
}

float TrafficSpeedLimit::Compute() {
    Limit limit;
    if (!ReadRoadLimit(limit)) return Global<const float>(NFS_AT(sharedFloatZero));
    if (!limit.skipMiddle) {
        LimitForCurvature(limit);
        LimitForFollowing(limit);
    }
    ApplyAccelerationBound(limit);
    // The native reply reloads the already narrowed answer word.
    float result;
    asm volatile("flds %1" : "=t"(result) : "m"(limit.answer) : "memory");
    return result;
}
} // namespace nfs::ai
