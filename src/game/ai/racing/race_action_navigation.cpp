#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/race/status/race_publication.h"
#include "game/ai/racing/aiactionrace.h"
#include "game/world/roads/wroadnav.h"
#include "game/race/parameters/race_parameters.h"
#include "game/math/legacy/rawmath.h"
#include "core/original.h"
#include "core/x87.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
long double SquaredDistance_401930(const float*, const float*);
long double UMath_Normalize(float*);
void Subtract3(const float*, const float*, float*);
}
namespace nfs::ai {
namespace {
template<class T> volatile T& Live(T& cell) { return reinterpret_cast<volatile T&>(cell); }
template<class T> volatile T& Global(unsigned address) { return *reinterpret_cast<volatile T*>(address); }
using Query = void* NFS_THISCALL(void*);
using Point = const float* NFS_THISCALL(void*);
using Heading = void NFS_THISCALL(void*, float*);
using Active = unsigned NFS_THISCALL(void*);
struct __attribute__((may_alias)) NavigationSourceTable {
    void* unk_00[8]; Point* position;
    void* unk_24[4]; Heading* heading;
    void* unk_38[4]; Query* navigator;
};
struct __attribute__((may_alias)) NavigationSource { NavigationSourceTable* volatile table; };
struct __attribute__((may_alias)) TrapSourceTable { void* unk_00[20]; Active* active; };
struct __attribute__((may_alias)) TrapSource { TrapSourceTable* volatile table; };
static_assert(offsetof(NavigationSourceTable, navigator) == 0x48);
static_assert(offsetof(NavigationSourceTable, heading) == 0x34);
static_assert(offsetof(TrapSourceTable, active) == 0x50);
NavigationSource* Source(void* volatile& pointer) { return static_cast<NavigationSource*>(pointer); }
world::WRoadNav* Navigator(AIActionRace& action) {
    auto* const source = Source(Live(action.field_40));
    return static_cast<world::WRoadNav*>(source->table->navigator(source));
}
void CopyVector(float* destination, const float* source) { __builtin_memcpy(destination, source, 12); }
float Rounded(long double value) {
    float answer;
    asm volatile("fstps %0" : "=m"(answer) : "t"(value) : "st", "memory");
    return answer;
}
unsigned short Compare(long double left, long double right) {
    unsigned short status;
    asm volatile("fcompp\n\tfnstsw %%ax" : "=a"(status) : "t"(left), "u"(right) : "st", "st(1)");
    return status;
}
bool Above(long double left, long double right) { return (Compare(left, right) & 0x4100u) == 0; }
bool Below(long double left, long double right) { return (Compare(left, right) & 0x0500u) == 0x0100u; }
const volatile float& Scalar(unsigned address) { return Global<float>(address); }
float ReadReach(const volatile RaceNavigationArguments& arguments) {
    using AliasedFloat = float __attribute__((may_alias));
    return *reinterpret_cast<const volatile AliasedFloat*>(&arguments.reachWord);
}
// The coefficient b is rounded for one factor, with its other factor still wide.
struct CircleIntersection { float b, twiceA, discriminant; };
CircleIntersection IntersectHeading(const float* velocity, const float* offset,
                                    float xSquare, float zSquare,
                                    const volatile RaceNavigationArguments& arguments) {
    const long double a = static_cast<long double>(velocity[0]) * velocity[0] +
                          static_cast<long double>(velocity[2]) * velocity[2];
    const long double b = 2.0L * (static_cast<long double>(velocity[2]) * offset[2] +
                                  static_cast<long double>(velocity[0]) * offset[0]);
    CircleIntersection result;
    result.b = Rounded(b);
    const long double product = b * result.b;
    const long double squaredOffset = static_cast<long double>(xSquare) + zSquare;
    const long double reach = ReadReach(arguments); // Native414A9C, after Normalize.
    const long double reachSquare = reach * ReadReach(arguments);
    const long double c = squaredOffset - reachSquare;
    result.discriminant = Rounded(product - (c * a) * Scalar(NFS_AT(earlySharedFloatFour)));
    result.twiceA = Rounded(a + a);
    return result;
}
struct __attribute__((may_alias)) RaceTrapStatus {
    unsigned char unk_0000[0x1968];
    race::RaceParameters* volatile parameters;
    unsigned char unk_196c[0x1e];
    unsigned char speedTraps;
    unsigned char unk_198b[0x2b79];
    int trapCount;
};
static_assert(offsetof(RaceTrapStatus, speedTraps) == 0x198a);
static_assert(offsetof(RaceTrapStatus, trapCount) == 0x4504);
static_assert(offsetof(RaceTrapStatus, trapCount) + sizeof(int) == 0x4508);
struct __attribute__((may_alias)) SpeedTrap { unsigned char unk_00[0x74]; void* volatile active; };
RaceTrapStatus* CurrentRace() { return static_cast<RaceTrapStatus*>(Global<void*>(::nfs::race::PublishedRaceStatus::Address())); }
struct __attribute__((may_alias)) TrapCell { SpeedTrap* volatile trigger; };
SpeedTrap* ReadTrap(unsigned index) {
    // Variable trailing table; no bound or complete status size is inferred.
    const unsigned address = reinterpret_cast<unsigned>(CurrentRace()) + 0x4508u + index * 4u;
    return reinterpret_cast<TrapCell*>(address)->trigger;
}
using TriggerPosition = void* NFS_THISCALL(void*, float*);
unsigned char ForceByte(const volatile RaceSpeedTrapArguments& arguments) {
    return *reinterpret_cast<const volatile unsigned char*>(&arguments.forceWord);
}
}

float AIActionRace::UpdateNavigation(const volatile RaceNavigationArguments& arguments) {
    if (Live(Navigator(*this)->field_2c0) != 0) return Scalar(NFS_AT(sharedFloatZero));
    world::WRoadNav* const nav = Navigator(*this);
    float navPoint[3];
    CopyVector(navPoint, nav->position);
    auto* const rigid = Source(Live(field_48));
    float carPoint[3];
    CopyVector(carPoint, rigid->table->position(rigid));
    // Each axis and each x/z square has its own native binary32 boundary.
    float offset[3];
    offset[2] = Rounded(static_cast<long double>(navPoint[2]) - carPoint[2]);
    offset[0] = Rounded(static_cast<long double>(navPoint[0]) - carPoint[0]);
    offset[1] = Rounded(static_cast<long double>(navPoint[1]) - carPoint[1]);
    const float zSquare = Rounded(static_cast<long double>(offset[2]) * offset[2]);
    const float xSquare = Rounded(static_cast<long double>(offset[0]) * offset[0]);
    const float distanceSquare = Rounded((static_cast<long double>(offset[1]) * offset[1] + xSquare) + zSquare);
    const float distance = Rounded(math::SquareRootRaw(distanceSquare));
    float velocity[3];
    CopyVector(velocity, &nav->field_bc);
    math::UMath_Normalize(velocity);
    const CircleIntersection circle = IntersectHeading(velocity, offset, xSquare, zSquare, arguments);
    if ((Compare(circle.discriminant, Scalar(NFS_AT(sharedFloatZero))) & 0x0100u) == 0 &&
        Above(circle.twiceA, Scalar(NFS_AT(sharedFloat1eMinus5)))) {
        const long double root = (SquareRoot(circle.discriminant) - circle.b) / circle.twiceA;
        const float roundedRoot = Rounded(root);
        if (Above(root, Scalar(NFS_AT(sharedFloatZero)))) {
            // Reach and heading are read again only after all geometry callbacks.
            const unsigned reach = arguments.reachWord;
            asm volatile("" : : "r"(reach) : "memory");
            const float* const heading = arguments.heading;
            nav->Advance(__builtin_bit_cast(unsigned, roundedRoot), heading, reach);
        }
    }
    nav->UpdateOccluded(1);
    return distance;
}

unsigned char AIActionRace::CheckSpeedTraps(const volatile RaceSpeedTrapArguments& arguments) {
    if (Live(field_74) == nullptr) return 0;
    RaceTrapStatus* const status = CurrentRace();
    if (Live(status->speedTraps) == 0) return 0;
    race::RaceParameters* const parameters = status->parameters;
    if (parameters == nullptr || parameters->RaceType() != 5) return 0;
    auto* const source = static_cast<TrapSource*>(Live(field_74));
    if (source->table->active(source) == 0) return 0; // Full EAX, not AL.
    if (Below(arguments.speed, Scalar(NFS_AT(earlySharedFloatTen)))) return 0;
    if (ForceByte(arguments) == 0 &&
        Below(static_cast<long double>(Live(speedLimit)) - Scalar(NFS_AT(earlySharedFloatFive)), arguments.speed)) return 0;

    auto* rigid = Source(Live(field_48));
    const float* const carPoint = rigid->table->position(rigid);
    rigid = Source(Live(field_48));
    float heading[3];
    rigid->table->heading(rigid, heading);
    const int count = Live(CurrentRace()->trapCount);
    for (int index = 0; index < count; ++index) {
        auto* const trap = ReadTrap(static_cast<unsigned>(index));
        if (trap->active == nullptr) continue;
        float position[3];
        CodeAt<TriggerPosition>(0x005db5e0u)(trap, position);
        const long double doubledLead = static_cast<long double>(arguments.lead) * 2.0L;
        const float reach = Rounded((doubledLead + Scalar(NFS_AT(sharedUnitAndBaseInterface))) * arguments.speed);
        const long double distanceSquare = math::SquaredDistance_401930(position, carPoint);
        if (!Above(static_cast<long double>(reach) * reach, distanceSquare)) continue;
        float offset[3];
        math::Subtract3(position, carPoint, offset);
        const long double length = math::UMath_Normalize(offset);
        const long double seconds = length / arguments.speed;
        if (!Below(seconds, arguments.timeLimit) &&
            ForceByte(arguments) == 0) continue;
        const long double aligned = (static_cast<long double>(offset[2]) * heading[2] +
                                     static_cast<long double>(offset[0]) * heading[0]) +
                                     static_cast<long double>(heading[1]) * offset[1];
        if (Above(aligned, Scalar(NFS_AT(earlySharedFloatHalf)))) return 1;
    }
    return 0;
}
}  // namespace nfs::ai
