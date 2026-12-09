#include "game/ai/pursuit/formation_timing.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/car/vehicles/helicopter_vehicle_kind.h"
#include "game/ai/legacy/groundsupportrequest.h"
#include "game/ai/pursuit/aipursuit.h"
#include "game/ai/pursuit/formation_assignment.h"
#include "game/ai/pursuit/pursuit_formation_interfaces.h"
#include "game/math/legacy/rawmath.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "core/hash.h"
#include "core/hook.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void*, unsigned);
void NFS_THISCALL Reserve_438b20(void*, unsigned);
void NFS_THISCALL Reserve_438c60(void*, unsigned);
}
namespace nfs::math {
long double LengthOf_410180(const float*);
float LargerThenCapped(float, float, float);
}
namespace nfs::ai {
void NFS_THISCALL AssignHeliGoal_419160(void*, void*);
namespace {
constexpr float formationRangeMargin = 60.0f;

using namespace formation;
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
using Reserve = void NFS_THISCALL(void*, unsigned);
using Push = void NFS_THISCALL(void*, const void*);
using Destructor = void NFS_THISCALL(void*);
using Distance = long double(const void*, const void*);
using LevelWord = const void* NFS_THISCALL(void*);
using InterfaceQuery = unsigned char NFS_THISCALL(void*, void**);

void* FindInterface(void* owner, unsigned key) {
    return stl::SortedFindValue8(Registry(owner), CodeAddress(key));
}
void** LiveVehicleEnd(AIPursuit& pursuit) {
    const unsigned count = pursuit.vehicleCount;
    return pursuit.vehicles + count;
}
// Snapshot all three words before reading the live target, with the original
// FLD/FSUB/FSTP DWORD order (443473..4434B1 and4415EC..441629).
void RelativeToTarget(const float* position, void* volatile& target, float* out) {
    asm volatile("mov 0(%1),%%eax\n\tmov %%eax,0(%0)\n\t"
                 "flds 0(%0)\n\tmov 4(%1),%%eax\n\tmov %%eax,4(%0)\n\t"
                 "mov 8(%1),%%eax\n\tmov %%eax,8(%0)\n\t"
                 "mov %2,%%eax\n\tfsubs 16(%%eax)\n\tfstps 0(%0)\n\t"
                 "flds 4(%0)\n\tfsubs 20(%%eax)\n\tfstps 4(%0)\n\t"
                 "flds 8(%0)\n\tfsubs 24(%%eax)\n\tfstps 8(%0)"
                 : : "r"(out), "r"(position), "m"(target)
                 : "eax", "memory", "st");
}
void FreeVector(ScratchVector& vector, unsigned stride,
                volatile int& state, int nextState, bool unconditional = false) {
    const unsigned first = vector.first;
    state = nextState;
    if (first != 0 || unconditional) {
        const int bytes = static_cast<int>(vector.capacity - first);
        const int count = stride == 4 ? bytes >> 2 : bytes / static_cast<int>(stride);
        memory::PoolFree(reinterpret_cast<void*>(first),
                         static_cast<unsigned>(count) * stride, nullptr);
    }
}
// 443829..443832: convert inner at extended width, snapshot the two
// integer words, then round inner. Outer reaches the callee through MOV only.
void ReadCircleArguments(CircleArguments& arguments, const int* inner,
                         const float* outer, const int* count) {
    asm volatile("fildl %3\n\tmov %4,%%eax\n\tmov %5,%%edx\n\t"
                 "fstps %0\n\tmov %%eax,%1\n\tmov %%edx,%2"
                 : "=m"(arguments.inner), "=m"(arguments.outer), "=m"(arguments.count)
                 : "m"(*inner), "m"(*outer), "m"(*count)
                 : "eax", "edx", "memory", "st");
}
float Elapsed(const volatile unsigned& word) {
    return __builtin_bit_cast(float, static_cast<unsigned>(word));
}
}

struct AIPursuit::FormationScratch {
    volatile int state;
    formation::ScratchVector cops, places, spots;
};
struct AIPursuit::FormationUpdate : FormationScratch {
    AIPursuit* pursuit;
    const volatile unsigned* elapsed;
    void* aim;
    void* teller;
    void* copCell;
    float relative[3];
    const unsigned char* matchedPlaces;
    void* supportCell;
    int holding;
    unsigned nearby;
    volatile float sum;
};
struct AIPursuit::OffsetUpdate : FormationScratch {
    AIPursuit* pursuit;
    void* steer;
    void* memberCell;
    float relative[3];
    formation::Spot spot;
    unsigned savedFirst, savedLast;
};

void AIPursuit::ReleaseFormationPart(void* payload) {
    auto& scratch = *static_cast<FormationScratch*>(payload);
    const int stage = scratch.state;
    scratch.state = stage - 1;
    if (stage == 2) CodeAt<Destructor>(0x00432790u)(&scratch.spots);
    else if (stage == 1) CodeAt<Destructor>(0x00432740u)(&scratch.places);
    else CodeAt<Destructor>(0x0042f930u)(&scratch.cops);
}
void AIPursuit::UnwindFormationParts(void* payload) {
    auto& scratch = *static_cast<FormationScratch*>(payload);
    if (scratch.state >= 0)
        platform::RunWithRuntimeCleanup(ReleaseFormationPart, UnwindFormationParts, payload);
}
void AIPursuit::UpdateFormation(unsigned elapsedWord) {
    UpdateFormationArgument(elapsedWord);
}
void AIPursuit::UpdateFormationArgument(const volatile unsigned& elapsedWord) {
    auto* subject = static_cast<formation::Target*>(target);
    if (subject->active == 0) return;
    void* const firstOwner = subject->motionOwner;
    if (firstOwner == nullptr) return;
    FormationUpdate update;
    update.pursuit = this;
    update.elapsed = &elapsedWord;
    update.aim = FindInterface(firstOwner, 0x00403700u);
    if (update.aim == nullptr) return;
    subject = static_cast<formation::Target*>(target);
    void* const owner = subject->motionOwner;
    if (owner == nullptr) return;
    update.teller = FindInterface(owner, 0x004039f0u);
    if (update.teller == nullptr) return;
    void* const definition = formationDefinition;
    formation::TableOf<formation::FormationTable>(definition).step(
        definition, elapsedWord, &field_48);
    update.state = -1;
    platform::RunWithRuntimeCleanup(RunFormationUpdate, UnwindFormationParts,
                                    static_cast<FormationScratch*>(&update));
}
void AIPursuit::RunFormationUpdate(void* payload) {
    auto& update = *static_cast<FormationUpdate*>(static_cast<FormationScratch*>(payload));
    auto& pursuit = *update.pursuit;
    update.cops.Initialize();
    update.state = 0;
    update.places.Initialize();
    const unsigned reserve = pursuit.vehicleCount;
    update.state = 1;
    CodeAt<Reserve>(0x00438920u)(&update.cops, reserve);
    stl::Reserve_438b20(&update.places, pursuit.vehicleCount);
    pursuit.GatherFormationParticipants(update);
    pursuit.MatchFormationParticipants(update);
    pursuit.MeasureFormationParticipants(update);
    pursuit.AdvanceFormationState(update);
    FreeVector(update.spots, 28, update.state, 1);
    FreeVector(update.places, 12, update.state, 0);
    FreeVector(update.cops, 4, update.state, -1);
}
void AIPursuit::GatherFormationParticipants(FormationUpdate& update) {
    void* const anchor = TableOf<AimTable>(update.aim).anchor(update.aim);
    volatile float range = static_cast<float>(CodeAt<Distance>(0x004100a0u)(
        TargetPosition(target), static_cast<unsigned char*>(anchor) + 0x98) +
        formationRangeMargin);
    for (void** cursor = vehicles, **end = cursor + vehicleCount;
         cursor != end; ++cursor, end = LiveVehicleEnd(*this)) {
        void* const vehicle = *cursor;
        void* const cop = FindInterface(vehicle, 0x004038e0u);
        update.copCell = cop;
        if (cop == nullptr) continue;
        if (TableOf<PursuitTable>(&field_48).excludes(&field_48, vehicle) != 0) continue;
        const bool helicopter = *TableOf<VehicleTable>(vehicle).kind(vehicle) == ::nfs::car::HelicopterVehicleKind();
        void* const body = TableOf<VehicleTable>(vehicle).body(vehicle);
        const float* const position = TableOf<BodyTable>(body).position(body);
        RelativeToTarget(position, target, update.relative);
        TableOf<CopTable>(cop).formationMode(cop, 0);
        if (helicopter) {
            if (primaryRoadblockGate == 0 && secondaryRoadblockGate == 0)
                AssignHeliGoal_419160(this, cop);
            continue;
        }
        void* const driver = TableOf<VehicleTable>(vehicle).driver(vehicle);
        if (TableOf<CopTable>(driver).active(driver) == 0) continue;
        if (math::LengthOf_410180(update.relative) > range) continue;
        TableOf<SteeringTable>(update.teller).place(update.teller, update.relative, 0);
        CodeAt<Push>(0x0043c550u)(&update.cops, &update.copCell);
        CodeAt<Push>(0x0043c630u)(&update.places, update.relative);
    }
}
void AIPursuit::MatchFormationParticipants(FormationUpdate& update) {
    update.spots.Initialize();
    auto* const definition = static_cast<Definition*>(formationDefinition);
    const unsigned first = definition->first;
    // 443569 reads first before arming the third vector at443571.
    asm volatile("" : : "r"(first) : "memory");
    update.state = 2;
    const unsigned wanted = first == 0 ? 0u :
        static_cast<unsigned>(static_cast<int>(definition->last - first) >> 5);
    stl::Reserve_438c60(&update.spots, wanted);
    SelectFormationSpots(this, &update.places, &update.spots);
    update.matchedPlaces = reinterpret_cast<const unsigned char*>(update.places.first);
    const unsigned spotsFirst = update.spots.first;
    if (update.matchedPlaces != nullptr &&
        static_cast<int>(update.places.last - reinterpret_cast<unsigned>(update.matchedPlaces)) / 12 != 0 &&
        spotsFirst != 0 && static_cast<int>(update.spots.last - spotsFirst) / 28 != 0)
        FormationAssignment::Assign(&update.places, &update.cops, &update.spots, 1);
    UpdateOutOfFormationOffsets();
}
void AIPursuit::MeasureFormationParticipants(FormationUpdate& update) {
    update.holding = 0;
    update.nearby = 0;
    update.sum = 0.0f;
    const unsigned char* spot = update.matchedPlaces;
    for (void** cursor = reinterpret_cast<void**>(update.cops.first);
         cursor != reinterpret_cast<void**>(update.cops.last); ++cursor, spot += 12) {
        void* const cop = *cursor;
        if (TableOf<CopTable>(cop).inFormation(cop) == 0) {
            TableOf<CopTable>(cop).nearSpot(cop, 0);
            continue;
        }
        ++update.holding;
        const float* const position = TableOf<CopTable>(cop).formationPosition(cop);
        const float* const mark = reinterpret_cast<const float*>(spot);
        if (formation::AccumulateNearbyFormation(position, mark, update.sum)) {
            TableOf<CopTable>(cop).nearSpot(cop, 1);
            ++update.nearby;
        } else TableOf<CopTable>(cop).nearSpot(cop, 0);
    }
}
void AIPursuit::AdvanceFormationState(FormationUpdate& update) {
    struct Context { AIPursuit* self; FormationUpdate* update; } context{this, &update};
    const formation::FormationTimingServices services{
        &context,
        +[](void* value) -> void* {
            auto& context = *static_cast<Context*>(value);
            auto& self = *context.self;
            void* level = nullptr;
            void* list = MotionOwner(self.target);
            if (list != nullptr) {
                void* const levels = FindInterface(list, 0x004037e0u);
                if (levels != nullptr) {
                    level = TableOf<LevelTable>(levels).attributes(levels);
                }
            }
            return level;
        },
        +[](void*, void* level) -> const float* {
            const void* found = ::nfs::attrib::GetValuePtr(level, 0xdb66950cu, 0);
            if (found == nullptr) found = ::nfs::attrib::DefaultValuePtr(4);
            return static_cast<const float*>(found);
        },
        +[](void* value) -> math::Calculation {
            auto& context = *static_cast<Context*>(value);
            auto& self = *context.self;
            void* definition = self.formationDefinition;
            return TableOf<FormationTable>(definition).duration(definition);
        },
        +[](void* value) -> math::Calculation {
            auto& context = *static_cast<Context*>(value);
            auto& self = *context.self;

            void* const source = MotionOwner(self.target);
            if (source == nullptr) return 0;
            void* const motion = TableOf<MotionOwnerTable>(source).motion(source);
            return TableOf<MotionTable>(motion).speed(motion);
        },
        +[](void*, void* level) { return static_cast<const float*>(CodeAt<LevelWord>(0x00402f50u)(level)); },
        +[](void*, void* level) { return static_cast<const int*>(CodeAt<LevelWord>(0x00402f30u)(level)); },
        +[](void*, void* level) { return static_cast<const int*>(CodeAt<LevelWord>(0x00403120u)(level)); },
        +[](void* value, float inner, unsigned outer, int count) -> unsigned char {
            auto& context = *static_cast<Context*>(value);
            auto& self = *context.self;

            CircleArguments arguments;
            arguments.cops = &context.update->cops;
            arguments.count = count;
            arguments.inner = inner;
            *reinterpret_cast<volatile unsigned*>(&arguments.outer) = outer;
            return self.AssignCircleArgument(arguments);
        },
        +[](void* value) {
            auto& context = *static_cast<Context*>(value);
            auto& self = *context.self;
            for (void** it = self.vehicles, **end = it + self.vehicleCount;
                 it != end; ++it, end = LiveVehicleEnd(self)) {
                void* const vehicle = *it;
                void* const skip = &self.field_48;
                if (!TableOf<PursuitTable>(skip).excludes(skip, vehicle)) {
                    continue;
                }
                if (CodeAt<InterfaceQuery>(0x0040e100u)(vehicle, &context.update->supportCell) != 0) {
                    void* const found = context.update->supportCell;
                    TableOf<SupportTable>(found).dismiss(found);
                }
            }
            reinterpret_cast<GroundSupportRequest*>(&self.field_1dc)->Reset();
        },
        +[](void* value) {
            auto& context = *static_cast<Context*>(value);
            auto& self = *context.self;
            void** const end = reinterpret_cast<void**>(context.update->cops.last);
            for (void** it = reinterpret_cast<void**>(context.update->cops.first); it != end; ++it) {
                void* const cop = *it;
                if (cop == nullptr) {
                    continue;
                }
                TableOf<CopTable>(cop).goal(
                    cop, reinterpret_cast<void*>(NFS_AT(sharedNullGameKey)));
                TableOf<CopTable>(cop).chase(
                    cop, self.target, 0);
            }
            for (void** it = self.vehicles, **end = it + self.vehicleCount;
                 it != end; ++it, end = LiveVehicleEnd(self)) {
                void* const vehicle = *it;
                void* const cop = FindInterface(vehicle, 0x004038e0u);
                if (cop == nullptr) {
                    continue;
                }
                void* const driver =
                    TableOf<VehicleTable>(vehicle).driver(vehicle);
                const unsigned goal = *TableOf<CopTable>(driver).currentGoal(driver);
                if (goal != *TableOf<CopTable>(cop).chaseGoal(cop) &&
                    goal != NFS_OBJ(data_0090D6F0)) {
                    continue;
                }
                TableOf<CopTable>(cop).goal(
                    cop, reinterpret_cast<void*>(NFS_AT(sharedNullGameKey)));
                TableOf<CopTable>(cop).chase(
                    cop, self.target, 0);
            }
        },
        +[](void* value) {
            auto& context = *static_cast<Context*>(value);
            auto& self = *context.self;
            return static_cast<Definition*>(self.formationDefinition)->tighteningEnabled != 0;
        },
        +[](void* value) -> math::Calculation {
            auto& context = *static_cast<Context*>(value);
            auto& self = *context.self;
            void* definition = self.formationDefinition;
            return TableOf<FormationTable>(definition).pace(definition);
        },
        +[](void* value) -> math::Calculation {
            auto& context = *static_cast<Context*>(value);
            auto& self = *context.self;
            void* definition = self.formationDefinition;
            return TableOf<FormationTable>(definition).tightening(definition);
        },
        +[](void* value) {
            auto& context = *static_cast<Context*>(value);
            auto& self = *context.self;
            return static_cast<Definition*>(self.formationDefinition)->count;
        },
        +[](void* value) {
            auto& context = *static_cast<Context*>(value);
            auto& self = *context.self;
            void** const end = reinterpret_cast<void**>(context.update->cops.last);
            for (void** it = reinterpret_cast<void**>(context.update->cops.first); it != end; ++it) {
                void* const cop = *it;
                if (cop == nullptr ||
                    !TableOf<CopTable>(cop).inFormation(cop)) {
                    continue;
                }
                if (*TableOf<CopTable>(cop).chaseGoal(cop) ==
                    NFS_OBJ(sharedNullGameKey)) {
                    continue;
                }
                TableOf<CopTable>(cop).finishFormation(cop);
            }
        }
    };
    formation::FormationProgress progress{update.holding, update.nearby, update.sum};
    formation::AdvanceFormationTiming({formationElapsed, formationTightening,
        circleAssigned, primaryRoadblockGate, secondaryRoadblockGate,
        groundSupportEnabled, circleThresholdOverride, supportState, heavySupportEntry},
        progress, *update.elapsed, services);
}

void AIPursuit::UpdateOutOfFormationOffsets() {
    OffsetUpdate update;
    update.pursuit = this;
    void* const owner = MotionOwner(target);
    update.steer = owner == nullptr ? nullptr : FindInterface(owner, 0x004039f0u);
    update.state = -1;
    platform::RunWithRuntimeCleanup(RunOffsetUpdate, UnwindFormationParts,
                                    static_cast<FormationScratch*>(&update));
}
void AIPursuit::RunOffsetUpdate(void* payload) {
    auto& update = *static_cast<OffsetUpdate*>(static_cast<FormationScratch*>(payload));
    auto& pursuit = *update.pursuit;
    update.cops.Initialize();
    update.state = 0;
    update.places.Initialize();
    const unsigned reserve = pursuit.vehicleCount;
    update.state = 1;
    CodeAt<Reserve>(0x00438920u)(&update.cops, reserve);
    stl::Reserve_438b20(&update.places, pursuit.vehicleCount);
    pursuit.GatherUnformedParticipants(update);
    const unsigned first = update.cops.first;
    const unsigned last = first == 0 ? 0u : update.cops.last;
    if (first == 0 || (static_cast<int>(last - first) >> 2) == 0) {
        FreeVector(update.places, 12, update.state, 0);
        // The native empty branch keeps its saved first through the offset free.
        update.state = -1;
        if (first != 0) memory::PoolFree(reinterpret_cast<void*>(first),
            static_cast<unsigned>(static_cast<int>(update.cops.capacity - first) >> 2) << 2,
            nullptr);
        return;
    }
    update.savedFirst = first;
    update.savedLast = last;
    pursuit.MatchUnformedParticipants(update);
    FreeVector(update.spots, 28, update.state, 1);
    FreeVector(update.places, 12, update.state, 0);
    // Native441886..4418AA also calls the pool for a null first here.
    FreeVector(update.cops, 4, update.state, -1, true);
}
void AIPursuit::GatherUnformedParticipants(OffsetUpdate& update) {
    for (void** cursor = vehicles, **end = cursor + vehicleCount;
         cursor != end; ++cursor, end = LiveVehicleEnd(*this)) {
        void* const vehicle = *cursor;
        if (*TableOf<VehicleTable>(vehicle).kind(vehicle) == ::nfs::car::HelicopterVehicleKind()) continue;
        void* const member = FindInterface(vehicle, 0x004038e0u);
        update.memberCell = member;
        if (member == nullptr) continue;
        if (TableOf<CopTable>(member).inFormation(member) != 0) continue;
        if (TableOf<PursuitTable>(&field_48).excludes(&field_48, vehicle) != 0) continue;
        void* const body = TableOf<VehicleTable>(vehicle).body(vehicle);
        const float* const position = TableOf<BodyTable>(body).position(body);
        RelativeToTarget(position, target, update.relative);
        if (update.steer != nullptr)
            TableOf<SteeringTable>(update.steer).place(update.steer, update.relative, 0);
        TableOf<CopTable>(member).nearSpot(member, 0);
        CodeAt<Push>(0x0043c550u)(&update.cops, &update.memberCell);
        CodeAt<Push>(0x0043c630u)(&update.places, update.relative);
    }
}
void AIPursuit::MatchUnformedParticipants(OffsetUpdate& update) {
    const unsigned first = update.savedFirst;
    const unsigned last = update.savedLast;
    const unsigned count = static_cast<unsigned>(static_cast<int>(last - first) >> 2);
    update.spots.Initialize();
    update.state = 2;
    stl::Reserve_438c60(&update.spots, count);
    if (update.cops.first != last) {
        update.spot.a = 0.0f;
        update.spot.b = 0.0f;
        update.spot.c = 0.0f;
        unsigned index = 0;
        for (unsigned cursor = first; cursor != last; cursor += 4, ++index) {
            formation::UnformedFormationSpot(index, &update.spot.x);
            update.spot.goal = NFS_OBJ(sharedNullGameKey);
            CodeAt<Push>(0x0043c6b0u)(&update.spots, &update.spot);
        }
    }
    FormationAssignment::Assign(&update.places, &update.cops, &update.spots, 0);
}

struct PursuitFormationEntries {
    __attribute__((noipa)) static void Update(AIPursuit* pursuit,
                                              const volatile unsigned& elapsed) {
        pursuit->UpdateFormationArgument(elapsed);
    }
    __attribute__((noipa)) static unsigned char Circle(
        AIPursuit* pursuit, formation::CircleArguments& arguments) {
        return pursuit->AssignCircleArgument(arguments);
    }
};
// The raw elapsed word is read again after callbacks; lend the actual entry cell.
__attribute__((naked)) void NFS_THISCALL UpdateFormation_443300(
    [[maybe_unused]] void* self, [[maybe_unused]] unsigned elapsed) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $4"
                 : : "i"(&PursuitFormationEntries::Update));
    __builtin_unreachable();
}
__attribute__((naked)) unsigned char NFS_THISCALL AssignCircle_4410a0(
    [[maybe_unused]] void* self, [[maybe_unused]] void* cops,
    [[maybe_unused]] int count, [[maybe_unused]] float inner,
    [[maybe_unused]] float outer) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $16"
                 : : "i"(&PursuitFormationEntries::Circle));
    __builtin_unreachable();
}
void NFS_THISCALL UpdateOffsets_4414e0(void* self) {
    static_cast<AIPursuit*>(self)->UpdateOutOfFormationOffsets();
}
}  // namespace nfs::ai
NFS_BIND_CODE(0x00443300, nfs::ai::UpdateFormation_443300);
NFS_DIAGNOSTIC_CODE(0x00443300, nfs::ai::UpdateFormation_443300);
NFS_BIND_CODE(0x004410a0, nfs::ai::AssignCircle_4410a0);
NFS_DIAGNOSTIC_CODE(0x004410a0, nfs::ai::AssignCircle_4410a0);
NFS_BIND_CODE(0x004414e0, nfs::ai::UpdateOffsets_4414e0);
NFS_DIAGNOSTIC_CODE(0x004414e0, nfs::ai::UpdateOffsets_4414e0);

namespace nfs::ai {
namespace {

unsigned InitializePullOverGoalHash() {
    const unsigned key = Named<decltype(HashString)>(&HashString)(
        reinterpret_cast<const char*>(NFS_AT(rdata_00891624, 0x4)));
    *reinterpret_cast<volatile unsigned*>(NFS_AT(data_0090D6F0)) = key;
    return key;
}

}  // namespace
}  // namespace nfs::ai

// AIGoalPullOver
NFS_BIND_CODE(0x008847a0, nfs::ai::InitializePullOverGoalHash);
NFS_DIAGNOSTIC_CODE(0x008847a0, nfs::ai::InitializePullOverGoalHash);
