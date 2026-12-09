#include "game/ai/ai_asset_names.h"
#include "game/car/vehicles/vehicle_runtime_names.h"
#include "core/hash.h"
#include "core/hook.h"
#include "game/memory/legacy/memory.h"
#include "game/ai/racing/aiactionrace.h"
#include "game/ai/goals/aiaction.h"
#include "game/sim/object.h"
#include "game/world/roads/wroadnav.h"
#include "platform/runtime_cleanup.h"
#include "core/original.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
namespace {
template<class T> volatile T& Live(T& cell) {
    return reinterpret_cast<volatile T&>(cell);
}
using Query = void* NFS_THISCALL(void*);
using Vector = void NFS_THISCALL(void*, float*);
using SetMode = void NFS_THISCALL(void*, unsigned);
using Wide = long double NFS_THISCALL(void*);
using Key = const unsigned* NFS_THISCALL(void*);

// Only callbacks observed by the three race-action transitions are typed.
struct __attribute__((may_alias)) SubjectTable {
    void* unk_00[8];
    Query* position;
    void* unk_24[4];
    Vector* volatile heading;
    void* unk_38[4];
    Query* vehicle;
    void* unk_4c;
    SetMode* mode;
    void* unk_54[4];
    Query* engagement;
    void* unk_68[7];
    Wide* readback;
    void* unk_88[2];
    Wide* measure;
    void* unk_94[3];
    Query* opponent;
    void* unk_a4[7];
    Key* goalKey;
};
static_assert(offsetof(SubjectTable, heading) == 0x34);
static_assert(offsetof(SubjectTable, vehicle) == 0x48);
static_assert(offsetof(SubjectTable, engagement) == 0x64);
static_assert(offsetof(SubjectTable, measure) == 0x90);
static_assert(offsetof(SubjectTable, opponent) == 0xa0);
static_assert(offsetof(SubjectTable, goalKey) == 0xc0);
struct __attribute__((may_alias)) Subject {
    SubjectTable* volatile table;
    void* volatile owner;
};
struct __attribute__((may_alias)) EngagementIdentity {
    unsigned unk_00;
    void* volatile identity;
};
struct __attribute__((may_alias)) EngagementRecord {
    unsigned unk_00[7];
    EngagementIdentity* volatile identity;
};
struct __attribute__((may_alias)) OpponentTable { void* unk_00[2]; Query* engagement; };
struct __attribute__((may_alias)) Opponent { OpponentTable* volatile table; };
struct __attribute__((may_alias)) GoalTable { void* unk_00[32]; Key* key; };
struct __attribute__((may_alias)) Goal { GoalTable* volatile table; };

Subject* SubjectOf(AIActionRace& action) {
    return static_cast<Subject*>(Live(action.field_40));
}
unsigned NameKey(const char* name) {
    // The action uses the 5CC240 hash, including for Physics enrollment.
    return ::nfs::HashString_5cc240(name);
}
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
}

struct AIActionRace::ReadinessProbe {
    AIActionRace* action;
    world::WRoadNav navigation;
    float heading[3];
    volatile bool constructed;
    unsigned char answer;
};

void AIActionRace::ReleaseNavigation(void* payload) {
    auto& probe = *static_cast<ReadinessProbe*>(payload);
    if (probe.constructed) {
        probe.constructed = false;
        probe.navigation.Destroy();
    }
}

void AIActionRace::TestNavigation(void* payload) {
    auto& probe = *static_cast<ReadinessProbe*>(payload);
    probe.navigation.Initialize();
    auto* subject = static_cast<Subject*>(Live(probe.action->field_48));
    SubjectTable* const table = subject->table;
    probe.constructed = true;
    table->heading(subject, probe.heading);
    subject = static_cast<Subject*>(Live(probe.action->field_48));
    SeatNavigator(&probe.navigation, subject, probe.heading);
    probe.answer = Live(probe.navigation.field_50);
    ReleaseNavigation(&probe);
}

unsigned char AIActionRace::CanBeAttempted() {
    if (Live(field_48) == nullptr || Live(field_40) == nullptr ||
        Live(field_3c) == nullptr || Live(field_4c) == nullptr ||
        Live(field_50) == nullptr) return 0;
    ReadinessProbe probe;
    probe.action = this;
    probe.constructed = false;
    platform::RunWithRuntimeCleanup(TestNavigation, ReleaseNavigation, &probe);
    return probe.answer;
}

void AIActionRace::PrepareVehicle() {
    Subject* subject = SubjectOf(*this);
    auto* const vehicle = static_cast<world::WRoadNav*>(subject->table->vehicle(subject));
    Live(vehicle->navigationMode) = 2;
    Live(vehicle->laneType) = 0;
    vehicle->SetCookieTrail(1);
    vehicle->ResetCookieTrail();
    subject = SubjectOf(*this);
    subject->table->mode(subject, 2);
    DiscardReadback(SubjectOf(*this));
}

void AIActionRace::ClassifyGoal() {
    using Cast = void* NFS_THISCALL(void*, void*);
    auto* const goal = static_cast<Goal*>(CodeAt<Cast>(0x005d59f0u)(
        SubjectOf(*this)->owner, CodeAddress<void*>(0x004038e0u)));
    Subject* const holder = SubjectOf(*this);
    // The subject is held across the hash callback; its table is read afterward.
    asm volatile("" : : "r"(holder) : "memory");
    const unsigned fleeing = NameKey(Text(NFS_AT(fleePursuitGoalName)));
    const bool isFleeing = *holder->table->goalKey(holder) == fleeing;
    Live(fleePursuitGoal) = isFleeing;

    bool engaged = isFleeing;
    if (!engaged) {
        Subject* subject = SubjectOf(*this);
        if (subject->table->opponent(subject) != nullptr) {
            subject = SubjectOf(*this);
            auto* const other = static_cast<Opponent*>(subject->table->opponent(subject));
            OpponentTable* const table = other->table;
            Subject* const owner = SubjectOf(*this);
            asm volatile("" : : "r"(owner), "r"(table) : "memory");
            auto* const theirsRecord = static_cast<EngagementRecord*>(table->engagement(other));
            EngagementIdentity* const theirs = theirsRecord->identity;
            auto* const oursRecord = static_cast<EngagementRecord*>(owner->table->engagement(owner));
            EngagementIdentity* const ours = oursRecord->identity;
            engaged = ours == nullptr ? theirs == nullptr :
                (theirs != nullptr && ours->identity == theirs->identity);
        }
    }
    Live(engagedWithOpponent) = engaged;
    bool ramming = false;
    if (engaged && goal != nullptr) {
        const unsigned wanted = NameKey(Text(NFS_AT(rdata_0089091C)));
        ramming = *goal->table->key(goal) == wanted;
    }
    Live(headOnRamGoal) = ramming;
}

void AIActionRace::EnrollPhysicsTask() {
    if (Live(physicsTask) != nullptr) return;
    unsigned physics = NameKey(Text(NFS_AT(physicsTaskName)));
    void* const task = reinterpret_cast<sim::SimObject*>(this)->AddTaskEncoded(
        &physics, 0x3e800000u, 0x3f800000u, 0);
    Live(physicsTask) = task;
}

void AIActionRace::BeginAction() {
    PrepareVehicle();
    ClassifyGoal();
    ComputePotentials();
    const unsigned char fleeing = CaptureOpeningMeasure(this);
    if (fleeing != 0) {
        Subject* const holder = SubjectOf(*this);
        auto* const vehicle = static_cast<world::WRoadNav*>(holder->table->vehicle(holder));
        Live(vehicle->field_51) = 0;
    }
    EnrollPhysicsTask();
}

void AIActionRace::FinishAction() {
    Subject* const subject = SubjectOf(*this);
    auto* const vehicle = static_cast<world::WRoadNav*>(subject->table->vehicle(subject));
    if (vehicle != nullptr) Live(vehicle->laneType) = 0;
    void* const task = Live(physicsTask);
    if (task != nullptr) {
        reinterpret_cast<sim::SimObject*>(this)->RemoveTask(task);
        Live(physicsTask) = nullptr;
    }
}
}  // namespace nfs::ai

namespace nfs::ai {
struct AIActionRace::Destruction {
    AIActionRace* self;
    volatile bool basePending;
    void* result;
};
void AIActionRace::UnwindDestruction(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    if (state.basePending) {
        state.basePending = false;
        reinterpret_cast<AIAction*>(state.self)->Destroy();
    }
}
void AIActionRace::RunDestruction(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    auto& self = *state.self;
    Live(self.field_0) = NFS_AT(rdata_00891088, 8);
    Live(self.field_8) = NFS_AT(rdata_00891088);
    void* const task = Live(self.physicsTask);
    state.basePending = true;
    asm volatile("" ::: "memory");
    if (task != nullptr) {
        reinterpret_cast<sim::SimObject*>(&self)->RemoveTask(task);
        Live(self.physicsTask) = nullptr;
    }
    state.basePending = false;
    asm volatile("" ::: "memory");
    Live(self.field_0) = NFS_AT(rdata_00890F94, 8);
    Live(self.field_8) = NFS_AT(rdata_00890F94);
    state.result = reinterpret_cast<sim::SimObject*>(&self)->DestroyResult();
}
void* AIActionRace::Destroy() {
    Destruction state{this, false, nullptr};
    platform::RunWithRuntimeCleanup(RunDestruction, UnwindDestruction, &state);
    return state.result;
}
void* NFS_THISCALL AIActionRace::DestroyEntry(AIActionRace* self) { return self->Destroy(); }
AIActionRace* AIActionRace::DeleteIncoming(AIActionRace* self,
                                         const volatile unsigned* flags) {
    self->Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(flags) & 1u) != 0 && self != nullptr) {
        memory::FastMemFree(memory::kFastMem, self, 0xb0, nullptr);
    }
    return self;
}
AIActionRace* NFS_THISCALL AIActionRace::Delete(AIActionRace*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "leal 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        :: [body] "i"(&AIActionRace::DeleteIncoming) : "memory");
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x00413e40, nfs::ai::AIActionRace::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x00413e40, nfs::ai::AIActionRace::DestroyEntry);
NFS_BIND_CODE(0x00422020, nfs::ai::AIActionRace::Delete);
NFS_DIAGNOSTIC_CODE(0x00422020, nfs::ai::AIActionRace::Delete);
