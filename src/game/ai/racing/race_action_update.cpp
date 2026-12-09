#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/race/status/race_publication.h"
#include "game/math/vectors/vector_constants.h"
#include "game/ai/racing/aiactionrace.h"
#include "game/ai/racing/race_drive_policy.h"
#include "game/sim/registered_interface.h"
#include "game/frontend/online/onlineracer.h"
#include "game/world/roads/wroadnav.h"
#include "game/race/parameters/race_parameters.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/legacy/table.h"
#include "core/original.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
const float* NFS_THISCALL GetLinearVelocity_409ef0(void*);
}
namespace nfs::math {
long double LengthOf_410180(const float*);
long double SquaredDistance_401930(const float*, const float*);
long double UMath_Normalize(float*);
void Scale3(const float*, float, float*);
}
namespace nfs::sweep06 { long double Distance_4100a0(const float*, const float*); }
namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::world { void NFS_THISCALL GetAxisZ_734cd0(void*, float*); }
namespace nfs::ai {
namespace {
constexpr float minimumRecoveryDisplacement = 60.0f;

template<class T> volatile T& Live(T& cell) { return reinterpret_cast<volatile T&>(cell); }
template<class T> volatile T& Global(unsigned address) { return *reinterpret_cast<volatile T*>(address); }
using Query = void* NFS_THISCALL(void*);
using Point = const float* NFS_THISCALL(void*);
using Vector = void NFS_THISCALL(void*, float*);
using ConstVector = void NFS_THISCALL(void*, const float*);
using Byte = unsigned char NFS_THISCALL(void*);
using Integer = int NFS_THISCALL(void*);
using Wide = long double NFS_THISCALL(void*);
using SetWord = void NFS_THISCALL(void*, unsigned);
struct __attribute__((may_alias)) StateTable {
    void* unk_00[8]; Byte* staging;
    void* unk_24[3]; Integer* transmission;
    void* unk_34[18]; Byte* mustStop;
    void* unk_80[4]; Wide* speed;
};
struct __attribute__((may_alias)) DriverTable {
    void* unk_00[11]; SetWord* mode;
    void* unk_30[2]; SetWord* speed;
    ConstVector* target;
    void* unk_40[2]; Query* navigator;
    void* unk_4c[6]; Query* engagement;
    void* unk_68[2]; SetWord* lookAhead;
    void* unk_74[17]; Query* turnNavigator;
    void* unk_bc[4]; Wide* skill;
};
struct __attribute__((may_alias)) RigidTable {
    void* unk_00[8]; Point* position;
    Point* forward;
    void* unk_28; Wide* speed;
    void* unk_30; Vector* heading;
};
struct __attribute__((may_alias)) OwnerTable { void* unk_00[8]; Query* registry; Byte* disablesNos; };
struct __attribute__((may_alias)) EngineTable { void* unk_00[7]; Wide* capacity; };
struct __attribute__((may_alias)) InputTable {
    void* unk_00[2]; Query* state;
    void* unk_0c[5]; SetWord* nos;
};
template<class Table> struct __attribute__((may_alias)) Interface { Table* volatile table; };
using VehicleState = Interface<StateTable>;
using Driver = Interface<DriverTable>;
using Rigid = Interface<RigidTable>;
using Owner = Interface<OwnerTable>;
using Engine = Interface<EngineTable>;
using Input = Interface<InputTable>;
struct __attribute__((may_alias)) LocalTable {
    void* unk_00; Query* subject;
    void* unk_08[19]; Query* rigid;
    void* unk_58[2]; Point* position;
    void* unk_64; Vector* forward;
};
using Local = Interface<LocalTable>;
struct __attribute__((may_alias)) TargetTable { void* unk_00[42]; Point* position; };
using TargetDriver = Interface<TargetTable>;
struct __attribute__((may_alias)) Target {
    unsigned char unk_00[0x10]; float position[3];
    Local* volatile owner;
    float direction[3];
    unsigned char valid;
};
struct __attribute__((may_alias)) Registry { unsigned unk_00; void* volatile entries; };
struct __attribute__((may_alias)) PlayerTable { void* unk_00[2]; Query* player; };
using PlayerHolder = Interface<PlayerTable>;
struct __attribute__((may_alias)) InputState { unsigned char unk_00[0x21]; unsigned char nos; };
struct __attribute__((may_alias)) FinishState {
    unsigned char unk_0000[0x1960]; int state;
    unsigned unk_1964; race::RaceParameters* volatile parameters;
    unsigned char unk_196c[0x2bdd]; unsigned char finished;
};
static_assert(offsetof(StateTable, speed) == 0x90);
static_assert(offsetof(StateTable, mustStop) == 0x7c);
static_assert(offsetof(DriverTable, skill) == 0xcc);
static_assert(offsetof(DriverTable, turnNavigator) == 0xb8);
static_assert(offsetof(RigidTable, heading) == 0x34);
static_assert(offsetof(LocalTable, rigid) == 0x54);
static_assert(offsetof(LocalTable, position) == 0x60);
static_assert(offsetof(FinishState, finished) == 0x4549);
Driver* Driving(AIActionRace& action) { return static_cast<Driver*>(Live(action.field_40)); }
Rigid* Body(AIActionRace& action) { return static_cast<Rigid*>(Live(action.field_48)); }
world::WRoadNav* Navigation(AIActionRace& action) {
    auto* const subject = Driving(action);
    return static_cast<world::WRoadNav*>(subject->table->navigator(subject));
}
const volatile float& Scalar(unsigned address) { return Global<float>(address); }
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
bool Above(long double a, long double b) { return (Compare(a, b) & 0x4100u) == 0; }
bool Below(long double a, long double b) { return (Compare(a, b) & 0x0500u) == 0x0100u; }
unsigned Raw(const float& value) {
    unsigned word;
    asm volatile("movl %1,%0" : "=r"(word) : "m"(value) : "memory");
    return word;
}
void Seek(world::WRoadNav* nav, const float* point, const float* heading = nullptr) {
    nav->FindPath(point, heading, nullptr);
}
using FetchTarget = unsigned char NFS_THISCALL(void*, void**);
using FindLocal = void*(unsigned);

void FleeDirection(void* localObject, Target* target, float* center, float* forward) {
    auto* const local = static_cast<Local*>(localObject);
    Local* subject;
    if (local != nullptr) {
        subject = static_cast<Local*>(local->table->subject(local));
        CopyVector(center, subject->table->position(subject));
        subject = static_cast<Local*>(local->table->subject(local));
        subject->table->forward(subject, forward);
    } else {
        CopyVector(center, target->position);
        CopyVector(forward, GetLinearVelocity_409ef0(target));
    }
    const long double forwardLength = math::UMath_Normalize(forward);
    if (!Below(forwardLength, Scalar(NFS_AT(sharedFloat1eMinus5)))) return;
    subject = local != nullptr ? static_cast<Local*>(local->table->subject(local)) : target->owner;
    auto* const rigid = static_cast<Rigid*>(subject->table->rigid(subject));
    rigid->table->heading(rigid, forward);
}
void FleePoint(AIActionRace& action, const float* center, float* forward, float* find) {
    auto* const rigid = Body(action);
    const float* const point = rigid->table->position(rigid);
    float offset[3];
    offset[0] = Rounded(static_cast<long double>(center[0]) - point[0]);
    offset[1] = Rounded(static_cast<long double>(center[1]) - point[1]);
    offset[2] = Rounded(static_cast<long double>(center[2]) - point[2]);
    const long double distance = math::LengthOf_410180(offset);
    if (Above(distance, Scalar(NFS_AT(earlySharedFloatFifty)))) {
        const float inverse = Rounded(static_cast<long double>(Scalar(NFS_AT(sharedUnitAndBaseInterface))) / distance);
        math::Scale3(offset, inverse, forward);
    }
    find[0] = Rounded(static_cast<long double>(forward[0]) * Scalar(NFS_AT(rdata_00891650)) + center[0]);
    find[1] = Rounded(static_cast<long double>(forward[1]) * Scalar(NFS_AT(rdata_00891650)) + center[1]);
    find[2] = Rounded(static_cast<long double>(forward[2]) * Scalar(NFS_AT(rdata_00891650)) + center[2]);
    float* const last = reinterpret_cast<float*>(&action.field_68);
    const long double moved = sweep06::Distance_4100a0(last, find);
    if (Below(moved, minimumRecoveryDisplacement)) {
        const long double separation = sweep06::Distance_4100a0(center, last);
        if (Above(separation, Scalar(NFS_AT(sharedFloat450)))) CopyVector(find, last);
    }
}
}  // namespace

struct AIActionRace::RuntimeFrame : RaceDriveFrame {
    world::WRoadNav* road;
    float desired[3];
    world::WRoadNav* nav;
};
namespace {
RaceDriveState DriveState(AIActionRace& a) {
    return {Live(a.speedLimit), Live(a.potentialSpeed), Live(a.lastAcceleration), Live(a.lastSpeed),
            Live(a.unstageTime), Live(a.nosTime), Live(a.turningAround), Live(a.driveSpeedWord)};
}
template<class Frame> struct RaceDriveContext { AIActionRace& action; Frame& frame; };
template<class Frame> RaceDriveSource DriveSource(RaceDriveContext<Frame>& context) {
    using Context = RaceDriveContext<Frame>;
    return {&context,
        [](void* p) -> math::Calculation { auto& a = static_cast<Context*>(p)->action; auto* d = Driving(a); return d->table->skill(d); },
        [](void* p, float curvature, float skill, unsigned char drag) -> math::Calculation {
            auto& a = static_cast<Context*>(p)->action;
            RaceSpeedArguments args{{Raw(curvature)}, {Raw(skill)}, {drag}};
            return a.GetPotentialSpeed(args);
        },
        [](void* p) -> math::Calculation { auto& a = static_cast<Context*>(p)->action; auto* d = static_cast<VehicleState*>(Live(a.field_3c)); return d->table->speed(d); },
        [](void* p) -> math::Calculation { auto& a = static_cast<Context*>(p)->action; auto* d = static_cast<Engine*>(Live(a.field_4c)); return d->table->capacity(d); },
        [](void* p) -> unsigned char { auto& a = static_cast<Context*>(p)->action; auto* d = static_cast<Input*>(Live(a.field_50)); auto* state = static_cast<InputState*>(d->table->state(d)); return Live(state->nos); },
        [](void* p, float speed, float skill, unsigned char nos, unsigned char drag) -> math::Calculation {
            auto& a = static_cast<Context*>(p)->action;
            RaceAccelerationArguments args{{Raw(speed)}, skill, {nos}, {drag}};
            return a.GetPotentialAcceleration(args);
        },
        [](void* p) -> math::Calculation { auto* d = Body(static_cast<Context*>(p)->action); return d->table->speed(d); },
        [](void* p) { return Live(static_cast<Context*>(p)->action.engagedWithOpponent) != 0; },
        [](void* p) { auto* d = Body(static_cast<Context*>(p)->action); return d->table->forward(d); },
        [](void* p) -> const float* { auto* d = Driving(static_cast<Context*>(p)->action); return static_cast<world::WRoadNav*>(d->table->turnNavigator(d))->position; },
        [](void* p, const float* target) { auto* d = Driving(static_cast<Context*>(p)->action); d->table->target(d, target); },
        [](void* p, unsigned speed) { auto* d = Driving(static_cast<Context*>(p)->action); d->table->speed(d, speed); },
        [](void* p, float speed, unsigned char nos, float skill) -> math::Calculation { RaceNosArguments args{speed, {nos}, skill}; return static_cast<Context*>(p)->action.GetPotentialNos(args); },
        [](void* p) { auto* d = static_cast<Owner*>(Live(static_cast<Context*>(p)->action.field_30)); return d->table->disablesNos(d) != 0; },
        [](void*, float skill) -> math::Calculation { return math::TableGetValue_6533b0(reinterpret_cast<const void*>(NFS_AT(data_008EB3A8)), skill); },
        [](void* p, float speed, float skill, float potential, unsigned char nos) -> unsigned char { RaceSpeedTrapArguments args{speed, skill, potential, nos}; return static_cast<Context*>(p)->action.CheckSpeedTraps(args); },
        [](void* p) { return static_cast<unsigned char>(static_cast<Context*>(p)->frame.road->IsOccluded()) != 0; },
        [](void* p) { return Live(static_cast<Context*>(p)->action.field_50); },
        [](void* p, unsigned word) { auto* input = static_cast<Input*>(p); input->table->nos(input, word); },
        [](void* p, unsigned mode) { auto* d = Driving(static_cast<Context*>(p)->action); d->table->mode(d, mode); }
    };
}
} // namespace

void AIActionRace::ReadFrame(RuntimeFrame& frame) {
    auto* state = static_cast<VehicleState*>(Live(field_3c));
    frame.stop = state->table->mustStop(state);
    state = static_cast<VehicleState*>(Live(field_3c));
    frame.drag = state->table->transmission(state) == 1;
    state = static_cast<VehicleState*>(Live(field_3c));
    frame.staging = state->table->staging(state);
    frame.road = Navigation(*this);
    CopyVector(frame.desired, ::nfs::math::vectorConstants.zeroVector);
    auto* const rigid = Body(*this);
    frame.carPosition = rigid->table->position(rigid);
}

void AIActionRace::SelectPursuitPath(RuntimeFrame& frame) {
    Live(frame.road->laneType) = 0;
    if (static_cast<unsigned char>(frame.road->IsFinding()) == 0) {
        auto* const driving = Driving(*this);
        auto* const target = static_cast<Target*>(driving->table->engagement(driving));
        void* targetDriver;
        CodeAt<FetchTarget>(0x0040e240u)(target, &targetDriver);
        float find[3];
        if (Live(fleePursuitGoal) != 0) {
            float center[3], forward[3];
            void* const local = CodeAt<FindLocal>(0x00425200u)(1);
            FleeDirection(local, target, center, forward);
            FleePoint(*this, center, forward, find);
        } else if (Live(headOnRamGoal) != 0) {
            CopyVector(find, target->position);
        } else {
            auto* const subject = static_cast<TargetDriver*>(targetDriver);
            CopyVector(find, subject->table->position(subject));
        }
        CopyVector(reinterpret_cast<float*>(&field_68), find);
        Seek(frame.road, find);
    }
    // Native428A7A loads last Y/Z as raw words before the three differences.
    float last[3];
    CopyVector(last, reinterpret_cast<const float*>(&field_68));
    const long double x = static_cast<long double>(last[0]) - frame.carPosition[0];
    const long double y = static_cast<long double>(last[1]) - frame.carPosition[1];
    const float z = Rounded(static_cast<long double>(last[2]) - frame.carPosition[2]);
    frame.desired[0] = Rounded(x);
    frame.desired[1] = Rounded(y);
    frame.desired[2] = z;
}

void AIActionRace::SelectRacePath(RuntimeFrame& frame) {
    Live(frame.road->laneType) = (0u - frame.drag) & 2u;
    auto* const status = static_cast<FinishState*>(Global<void*>(::nfs::race::PublishedRaceStatus::Address()));
    if (status == nullptr || Live(status->state) != 1) return;
    race::RaceParameters* const parameters = status->parameters;
    if (parameters == nullptr || parameters->Read<unsigned>(0xb0a24adcu) == 0) return;
    auto* driving = Driving(*this);
    auto* const target = static_cast<Target*>(driving->table->engagement(driving));
    if (Live(target->valid) == 0 ||
        Live(static_cast<FinishState*>(Global<void*>(::nfs::race::PublishedRaceStatus::Address()))->finished) != 0) {
        frame.stop = 1;
        return;
    }
    const float* const position = target->position;
    world::WRoadNav* const nav = Navigation(*this);
    if (Live(nav->navigationMode) == 3 || static_cast<unsigned char>(nav->IsFinding()) != 0) return;
    float* const last = reinterpret_cast<float*>(&field_68);
    const long double movedSquare = math::SquaredDistance_401930(position, last);
    if (!Below(movedSquare, Scalar(NFS_AT(sharedUnitAndBaseInterface))) ||
        world::WRoadNav::IsSegmentInCookieTrail(nav, Live(nav->field_2da), 1) == 0) {
        float direction[3];
        CopyVector(direction, target->direction);
        Seek(nav, position, direction);
        CopyVector(last, position);
    }
}

void AIActionRace::SelectPath(RuntimeFrame& frame) {
    auto* const owner = static_cast<Owner*>(Live(field_30));
    auto* const registry = static_cast<Registry*>(owner->table->registry(owner));
    void* found = nullptr;
    if (registry != nullptr) found = stl::SortedFindValue8(registry->entries,
        sim::RegisteredInterface::Key<sim::RegisteredInterface::Kind::OnlinePlayer>());
    if (found != nullptr) {
        auto* const holder = static_cast<PlayerHolder*>(found);
        void* const player = holder->table->player(holder);
        if (player == nullptr || Global<unsigned char>(reinterpret_cast<unsigned>(player) + 0xfa0u) == 0) return;
        Live(frame.road->laneType) = 0;
        if (static_cast<unsigned char>(frame.road->IsFinding()) == 0) {
            float* const last = reinterpret_cast<float*>(&field_68);
            static_cast<frontend::OnlineRacer*>(player)->CopyPosition(last);
            Seek(frame.road, last);
        }
        world::GetAxisZ_734cd0(player, frame.desired);
    } else if (Live(engagedWithOpponent) != 0) {
        SelectPursuitPath(frame);
    } else {
        SelectRacePath(frame);
    }
}

void AIActionRace::ReadLookAhead(RuntimeFrame& frame) {
    const void* const table = reinterpret_cast<const void*>(NFS_AT(data_008EB434) + (frame.drag != 0 ? 20u : 0u));
    const float lookAhead = Rounded(math::TableGetValue_6533b0(table, __builtin_bit_cast(float, Raw(speedLimit))));
    const unsigned lookAheadWord = Raw(lookAhead);
    RaceNavigationArguments arguments = {lookAheadWord, frame.desired};
    UpdateNavigation(arguments);
    auto* const subject = Driving(*this);
    subject->table->lookAhead(subject, lookAheadWord);
    frame.nav = Navigation(*this);
    frame.navPosition = frame.nav->position;
    frame.occluded = Live(frame.nav->trailEnabled) != 0 &&
        (Live(frame.nav->occlusion[0]) != nullptr || Live(frame.nav->occlusion[1]) != nullptr)
        ? frame.nav->occludedPosition : frame.navPosition;
}

void AIActionRace::EvaluateDrive(RuntimeFrame& frame) {
    auto* const rigid = Body(*this);
    const float* const direction = rigid->table->forward(rigid);
    const float curvature = Rounded(world::WRoadNav::CookieTrailCurvature(frame.nav, frame.carPosition, direction));
    auto state = DriveState(*this);
    RaceDriveContext context{*this, frame};
    const auto source = DriveSource(context);
    EvaluateRaceDrive(frame, curvature, state, source);
}

void AIActionRace::PublishDrive(RuntimeFrame& frame, const volatile float& elapsed) {
    auto state = DriveState(*this);
    RaceDriveContext context{*this, frame};
    const auto source = DriveSource(context);
    const RaceDriveTuning tuning{Scalar(NFS_AT(rdata_008910F4)),
        Scalar(NFS_AT(sharedMetresPerSecondPerMilePerHour)), Scalar(NFS_AT(rdata_00891648)),
        Scalar(NFS_AT(rdata_008915F4)), Scalar(NFS_AT(rdata_00891640)), Scalar(NFS_AT(sharedFloat0p15))};
    PublishRaceDrive(frame, elapsed, state, source, tuning);
}

void AIActionRace::Update(const volatile float& elapsed) {
    RuntimeFrame frame;
    ReadFrame(frame);
    SelectPath(frame);
    ReadLookAhead(frame);
    EvaluateDrive(frame);
    PublishDrive(frame, elapsed);
}
}  // namespace nfs::ai
