#if defined(__x86_64__)
#include "game/ai/pursuit/aiactionpursuitoffroad.h"
#include "game/ai/pursuit/offroad_pursuit_interfaces.h"
#include "game/world/roads/wroadnav.h"
#include <bit>
#include <cstdint>
#include <type_traits>
namespace nfs::ai {
namespace {
template<class Real, class Operation>
Real Binary(Real first, Real second, Operation operation) {
    using Word = std::conditional_t<sizeof(Real) == 4, std::uint32_t, std::uint64_t>;
    constexpr Word sign = Word(1) << (sizeof(Real) * 8 - 1);
    constexpr Word quiet = sizeof(Real) == 4 ? Word(0x00400000u) : Word(0x0008000000000000ull);
    constexpr Word exponent = sizeof(Real) == 4 ? Word(0x7f800000u) : Word(0x7ff0000000000000ull);
    const Word a = std::bit_cast<Word>(first), b = std::bit_cast<Word>(second);
    const Word magnitudeA = a & ~sign, magnitudeB = b & ~sign;
    // x87 picks the larger quiet-NaN significand and prefers positive on
    // an equal-payload tie. SSE binary arithmetic selects its first NaN.
    if (magnitudeA > exponent && magnitudeB > exponent) {
        Word selected;
        if ((a & quiet) != (b & quiet)) selected = (a & quiet) != 0 ? a : b;
        else if (magnitudeA != magnitudeB) selected = magnitudeA > magnitudeB ? a : b;
        else selected = a & b;
        return std::bit_cast<Real>(selected | quiet);
    }
    return operation(first, second);
}
template<class Real> Real Add(Real a, Real b) {
    return Binary(a, b, [](Real x, Real y) { return x + y; });
}
template<class Real> Real Subtract(Real a, Real b) {
    return Binary(a, b, [](Real x, Real y) { return x - y; });
}
template<class Real> Real Multiply(Real a, Real b) {
    return Binary(a, b, [](Real x, Real y) { return x * y; });
}
template<class Real> Real Divide(Real a, Real b) {
    return Binary(a, b, [](Real x, Real y) { return x / y; });
}
}  // namespace
struct AIActionPursuitOffRoad::RoadAffinityUpdate {
    float near[2], far[2], drift[2], sine, cosine;
    float nearSpan, nearRatio, nearWeight;
    math::Calculation farSpan, farRatio, farWeight;
};
void AIActionPursuitOffRoad::UpdateRoadAffinity(float* away) {
    float* const volatile output = away;
    UpdateRoadAffinityArgument(output);
}
void AIActionPursuitOffRoad::UpdateRoadAffinityArgument(float* const volatile& away) {
    RoadAffinityUpdate update;
    SnapshotRoadEdges(update);
    WeightRoadEdges(update);
    WriteRoadAffinity(update, away);
}
void AIActionPursuitOffRoad::SnapshotRoadEdges(RoadAffinityUpdate& update) {
    void* const ai = vehicleAI;
    const auto* const nav = static_cast<const world::WRoadNav*>(
        offroad::TableOf<offroad::VehicleAITab>(ai).road(ai));
    offroad::RoadEdges edgeView{};
    __builtin_memcpy(edgeView.nearPoint,nav->currentCookie.words,6*sizeof(float));
    const auto* const edges=&edgeView;
    void* body = rigidBody;
    const float* const position = offroad::TableOf<offroad::BodyTab>(body).position(body);
    body = rigidBody;
    const float* const velocity = offroad::TableOf<offroad::BodyTab>(body).velocity(body);
    math::WithPrecision([&]<class Real> {
        update.sine = -edges->heading[0];
        __builtin_memcpy(&update.cosine, &edges->heading[1], sizeof(float));
        update.near[0] = static_cast<float>(Subtract(Real(position[0]), Real(edges->nearPoint[0])));
        update.near[1] = static_cast<float>(Subtract(Real(position[2]), Real(edges->nearPoint[1])));
        update.far[0] = static_cast<float>(Subtract(Real(position[0]), Real(edges->farPoint[0])));
        const Real farZ = Subtract(Real(position[2]), Real(edges->farPoint[1]));
        __builtin_memcpy(update.drift, velocity, sizeof(float));
        __builtin_memcpy(update.drift + 1, velocity + 2, sizeof(float));
        update.far[1] = static_cast<float>(farZ);
    });
}
void AIActionPursuitOffRoad::WeightRoadEdges(RoadAffinityUpdate& update) {
    math::WithPrecision([&]<class Real> {
        const Real behind = -Add(Multiply(Real(update.far[1]), Real(update.sine)),
                                 Multiply(Real(update.far[0]), Real(update.cosine)));
        const float drift = static_cast<float>(Add(Multiply(Real(update.drift[1]), Real(update.sine)),
            Multiply(Real(update.drift[0]), Real(update.cosine))));
        const Real ahead = Add(Multiply(Real(update.near[1]), Real(update.sine)),
                               Multiply(Real(update.near[0]), Real(update.cosine)));
        const Real nearSpan = Add(ahead, Real(1.0f));
        update.nearSpan = 0.1f > nearSpan ? 0.1f : static_cast<float>(nearSpan);
        const Real farSpan = Add(behind, Real(1.0f));
        update.farSpan = 0.1f > farSpan ? Real(0.1f) : farSpan;
        const Real lifted = -Real(drift);
        const Real nearDrift = 0.0f > lifted ? Real(0.0f) : lifted;
        update.nearRatio = static_cast<float>(Divide(nearDrift, Real(update.nearSpan)));
        const Real farDrift = 0.0f > Real(drift) ? Real(0.0f) : Real(drift);
        update.farRatio = Divide(farDrift, Real(update.farSpan));
        update.nearWeight = static_cast<float>(Add(
            Divide(Real(0.5f), Multiply(Real(update.nearSpan), Real(update.nearSpan))),
            Add(Multiply(Real(update.nearRatio), Real(update.nearRatio)),
                Multiply(Real(update.nearRatio), Real(update.nearRatio)))));
        update.farWeight = Add(
            Divide(Real(0.5f), Multiply(Real(update.farSpan), Real(update.farSpan))),
            Add(Multiply(Real(update.farRatio), Real(update.farRatio)),
                Multiply(Real(update.farRatio), Real(update.farRatio))));
        constexpr float maximum = std::bit_cast<float>(0x41de38e4u);
        if (maximum < update.nearWeight) update.nearWeight = maximum;
        if (maximum < update.farWeight) update.farWeight = Real(maximum);
    });
}
void AIActionPursuitOffRoad::WriteRoadAffinity(RoadAffinityUpdate& update,
                                              float* const volatile& output) {
    math::WithPrecision([&]<class Real> {
        const Real negativeFar = -Real(update.farWeight);
        const Real farX = Multiply(Real(update.cosine), negativeFar);
        const Real nearX = Multiply(Real(update.cosine), Real(update.nearWeight));
        asm volatile("" : : "x"(farX), "x"(nearX) : "memory");
        float* const away = output;
        away[0] = static_cast<float>(Add(farX, nearX));
        away[1] = static_cast<float>(Add(Multiply(Real(0.0f), negativeFar), Multiply(Real(0.0f), Real(update.nearWeight))));
        away[2] = static_cast<float>(Add(Multiply(Real(update.sine), negativeFar), Multiply(Real(update.sine), Real(update.nearWeight))));
    });
}
void AIActionPursuitOffRoad_UpdateRoadAffinity(void* self, float* away) {
    static_cast<AIActionPursuitOffRoad*>(self)->UpdateRoadAffinity(away);
}
}  // namespace nfs::ai
#else
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/ai/pursuit/aiactionpursuitoffroad.h"
#include "game/ai/pursuit/offroad_pursuit_interfaces.h"
#include "core/hook.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
namespace {
using namespace offroad;
float Constant(unsigned address) { return *reinterpret_cast<const float*>(address); }
}
struct AIActionPursuitOffRoad::RoadAffinityUpdate {
    float near[2], far[2], drift[2], sine, cosine;
    float nearSpan, nearRatio, nearWeight;
    long double farSpan, farRatio, farWeight;
};

void AIActionPursuitOffRoad::UpdateRoadAffinity(float* away) {
    float* const volatile output = away;
    UpdateRoadAffinityArgument(output);
}
void AIActionPursuitOffRoad::UpdateRoadAffinityArgument(float* const volatile& away) {
    RoadAffinityUpdate update;
    SnapshotRoadEdges(update);
    WeightRoadEdges(update);
    WriteRoadAffinity(update, away);
}
void AIActionPursuitOffRoad::SnapshotRoadEdges(RoadAffinityUpdate& update) {
    static_assert(offsetof(RoadAffinityUpdate, drift) == 16);
    static_assert(offsetof(RoadAffinityUpdate, sine) == 24);
    static_assert(offsetof(RoadAffinityUpdate, cosine) == 28);
    void* const ai = vehicleAI;
    const auto* const edges = static_cast<const RoadEdges*>(TableOf<VehicleAITab>(ai).road(ai));
    void* body = rigidBody;
    const float* const position = TableOf<BodyTab>(body).position(body);
    body = rigidBody;  // 406B8D: the position callback may replace the owner.
    const float* const velocity = TableOf<BodyTab>(body).velocity(body);
    // 406B97..406BFF: raw heading/drift words and the four DWORD differences.
    // Drift is sampled before the final far-z rounding; no float argument copy.
    const void* pointers[3] = {edges, position, velocity};
    asm volatile(
        "mov 0(%1),%%ecx\n\tmov 4(%1),%%edx\n\tmov 8(%1),%%eax\n\t"
        "flds 28(%%ecx)\n\tfchs\n\tpush %%eax\n\tmov 32(%%ecx),%%eax\n\t"
        "fstps 24(%0)\n\tmov %%eax,28(%0)\n\t"
        "flds 0(%%edx)\n\tfsubs 12(%%ecx)\n\tfstps 0(%0)\n\t"
        "flds 8(%%edx)\n\tfsubs 16(%%ecx)\n\tfstps 4(%0)\n\t"
        "flds 0(%%edx)\n\tfsubs 20(%%ecx)\n\tfstps 8(%0)\n\t"
        "flds 8(%%edx)\n\tfsubs 24(%%ecx)\n\t"
        "pop %%edx\n\tmov 0(%%edx),%%ecx\n\tmov 8(%%edx),%%eax\n\t"
        "mov %%ecx,16(%0)\n\tmov %%eax,20(%0)\n\tfstps 12(%0)"
        : : "r"(&update), "r"(pointers)
        : "eax", "ecx", "edx", "memory", "st");
}
void AIActionPursuitOffRoad::WeightRoadEdges(RoadAffinityUpdate& update) {
    const long double behind = -(Wide(update.far[1]) * update.sine +
                                  Wide(update.far[0]) * update.cosine);
    const float drift = Round(Wide(update.drift[1]) * update.sine +
                              Wide(update.drift[0]) * update.cosine);
    const long double ahead = Wide(update.near[1]) * update.sine +
                              Wide(update.near[0]) * update.cosine;
    const long double nearSpan = ahead + Constant(NFS_AT(sharedUnitAndBaseInterface));
    if (Constant(NFS_AT(earlySharedFloat0p1)) > nearSpan) {
        const unsigned minimum = 0x3dcccccdu;  // native406C69 immediate DWORD
        __builtin_memcpy(&update.nearSpan, &minimum, sizeof minimum);
    } else {
        update.nearSpan = Round(nearSpan);
    }
    const long double farSpan = behind + Constant(NFS_AT(sharedUnitAndBaseInterface));
    update.farSpan = Constant(NFS_AT(earlySharedFloat0p1)) > farSpan ?
        Wide(Constant(NFS_AT(earlySharedFloat0p1))) : farSpan;
    const long double lifted = -Wide(drift);
    const long double nearDrift = Constant(NFS_AT(sharedFloatZero)) > lifted ?
        Wide(Constant(NFS_AT(sharedFloatZero))) : lifted;
    update.nearRatio = Round(nearDrift / update.nearSpan);
    const long double farDrift = Constant(NFS_AT(sharedFloatZero)) > Wide(drift) ?
        Wide(Constant(NFS_AT(sharedFloatZero))) : Wide(drift);
    update.farRatio = farDrift / update.farSpan;
    update.nearWeight = Round(Constant(NFS_AT(earlySharedFloatHalf)) /
        (Wide(update.nearSpan) * update.nearSpan) +
        (Wide(update.nearRatio) * update.nearRatio + Wide(update.nearRatio) * update.nearRatio));
    update.farWeight = Constant(NFS_AT(earlySharedFloatHalf)) /
        (update.farSpan * update.farSpan) +
        (update.farRatio * update.farRatio + update.farRatio * update.farRatio);
    if (Constant(NFS_AT(rdata_00890D40)) < update.nearWeight) {
        const unsigned maximum = 0x41de38e4u;  // native406D16 immediate DWORD
        __builtin_memcpy(&update.nearWeight, &maximum, sizeof maximum);
    }
    if (Constant(NFS_AT(rdata_00890D40)) < update.farWeight) {
        update.farWeight = Wide(Constant(NFS_AT(rdata_00890D40)));
    }
}
void AIActionPursuitOffRoad::WriteRoadAffinity(RoadAffinityUpdate& update,
                                              float* const volatile& output) {
    // 406D38..406D99: keep -farWeight wide and do not reduce the zero-axis
    // products algebraically. The first two products precede the pointer read.
    const unsigned axes[3] = {RawWord(&update.cosine), 0u, RawWord(&update.sine)};
    asm volatile("fldt %1\n\tfchs\n\tflds 0(%0)\n\tfmul %%st(1),%%st\n\t"
                 "flds 0(%0)\n\tfmuls %2\n\tmov %3,%%eax\n\t"
                 "faddp\n\tfstps 0(%%eax)\n\t"
                 "flds 4(%0)\n\tfmul %%st(1),%%st\n\t"
                 "flds 4(%0)\n\tfmuls %2\n\tfaddp\n\tfstps 4(%%eax)\n\t"
                 "flds 8(%0)\n\tfmul %%st(1),%%st\n\t"
                 "flds 8(%0)\n\tfmuls %2\n\tfaddp\n\tfstps 8(%%eax)\n\tfstp %%st(0)"
                 : : "r"(axes), "m"(update.farWeight),
                     "m"(update.nearWeight), "m"(output)
                 : "eax", "memory", "st", "st(1)", "st(2)");
}
struct OffRoadAffinityEntry {
    __attribute__((noipa)) static void Run(AIActionPursuitOffRoad* action,
                                          float* const volatile& output) {
        action->UpdateRoadAffinityArgument(output);
    }
};
__attribute__((naked)) void NFS_THISCALL AIActionPursuitOffRoad_UpdateRoadAffinity(
    [[maybe_unused]] void* self, [[maybe_unused]] float* away) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $4"
                 : : "i"(&OffRoadAffinityEntry::Run));
    __builtin_unreachable();
}
}  // namespace nfs::ai
NFS_BIND_CODE(0x00406b70, nfs::ai::AIActionPursuitOffRoad_UpdateRoadAffinity);
NFS_DIAGNOSTIC_CODE(0x00406b70, nfs::ai::AIActionPursuitOffRoad_UpdateRoadAffinity);
#endif
