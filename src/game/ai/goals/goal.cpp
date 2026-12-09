#include "game/ai/goals/goal.h"
#include "game/ai/vehicles/dispatch_tables.h"
#include "core/original_data/copy.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "game/runtime/original_data/objects.h"
#include "core/hash.h"
#include "core/hook.h"
#include "game/ai/original_data/objects.h"

namespace nfs::stl {
void NFS_THISCALL ListIncsize(void*, unsigned);
}
namespace nfs::ai {
struct GoalActionTable;
struct __attribute__((may_alias)) GoalAction {
    const GoalActionTable* volatile table;
    unsigned char unknown04[0x30];
    const char* volatile name;
    unsigned volatile nameHash;
    unsigned char unknown3c[8];
    unsigned volatile scoreBits;
};
struct __attribute__((may_alias)) GoalActionTable {
    unsigned unknown00[2];
    bool (NFS_THISCALL *volatile canActivate)(GoalAction*, unsigned);
    bool (NFS_THISCALL *volatile canYield)(GoalAction*);
    unsigned unknown10;
    void (NFS_THISCALL *volatile activate)(GoalAction*, unsigned);
    void (NFS_THISCALL *volatile deactivate)(GoalAction*, unsigned);
};
static_assert(offsetof(GoalAction, name) == 0x34);
static_assert(offsetof(GoalAction, nameHash) == 0x38);
static_assert(offsetof(GoalAction, scoreBits) == 0x44);
static_assert(offsetof(GoalActionTable, canActivate) == 8);
static_assert(offsetof(GoalActionTable, deactivate) == 0x18);
namespace {
// The None, Spline and Strafe classes have distinct canYield slots.
enum class YieldingAction { None, Spline, Strafe };

template <YieldingAction>
__attribute__((naked, noipa)) bool NFS_THISCALL AlwaysYields(GoalAction*) {
    asm volatile("movb $1, %%al\n\tret" ::: "eax");
}

using ActionFactory = GoalAction*(void* const*);
struct __attribute__((may_alias)) RegisteredAction {
    unsigned volatile key;
    ActionFactory* volatile create;
    RegisteredAction* volatile next;
};
unsigned HashName(const char* name) {
    return ::nfs::HashString_5cc240(name);
}

static_assert(sizeof(RegisteredAction) == 12);
static_assert(offsetof(RegisteredAction, create) == 4);
static_assert(offsetof(RegisteredAction, next) == 8);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
// The startup callback publishes complete linked-list nodes. Keep each node
// in a single subsection; the original field labels still name its members.
#define NFS_DEFINE_REGISTRY_RECORD(section, prefix, base, callback, next) \
    NFS_COPY_##section(0x##base) constinit RegisteredAction \
        NFS_COPY_NAME(goalActionRecord_##base){}; \
    NFS_COPY_ALIAS(prefix##_##base, goalActionRecord_##base, 0x00); \
    NFS_COPY_ALIAS(prefix##_##callback, goalActionRecord_##base, 0x04); \
    NFS_COPY_ALIAS(prefix##_##next, goalActionRecord_##base, 0x08)

NFS_DEFINE_REGISTRY_RECORD(DATA, data, 0090D654, 0090D658, 0090D65C);
NFS_DEFINE_REGISTRY_RECORD(DATA, data, 0090D6C0, 0090D6C4, 0090D6C8);
NFS_DEFINE_REGISTRY_RECORD(DATA, data, 0090D6CC, 0090D6D0, 0090D6D4);
NFS_DEFINE_REGISTRY_RECORD(DATA, data, 0090D6D8, 0090D6DC, 0090D6E0);
NFS_DEFINE_REGISTRY_RECORD(DATA, data, 0090D6F4, 0090D6F8, 0090D6FC);
NFS_DEFINE_REGISTRY_RECORD(DATA, data, 0090D700, 0090D704, 0090D708);
NFS_DEFINE_REGISTRY_RECORD(DATA, data, 0090D724, 0090D728, 0090D72C);
NFS_DEFINE_REGISTRY_RECORD(DATA, data, 0090D748, 0090D74C, 0090D750);
NFS_DEFINE_REGISTRY_RECORD(DATA, data, 0090D76C, 0090D770, 0090D774);
NFS_DEFINE_REGISTRY_RECORD(DATA, data, 0090D790, 0090D794, 0090D798);
NFS_DEFINE_REGISTRY_RECORD(DATA, data, 0090D7B4, 0090D7B8, 0090D7BC);
NFS_DEFINE_REGISTRY_RECORD(DATA, data, 0090D7D4, 0090D7D8, 0090D7DC);
NFS_DEFINE_REGISTRY_RECORD(DATA, data, 0090D7EC, 0090D7F0, 0090D7F4);
NFS_DEFINE_REGISTRY_RECORD(DATA, data, 0090D804, 0090D808, 0090D80C);
NFS_DEFINE_REGISTRY_RECORD(DATA, data, 0090D88C, 0090D890, 0090D894);
NFS_DEFINE_REGISTRY_RECORD(DATA, data, 0090D8A4, 0090D8A8, 0090D8AC);

#undef NFS_DEFINE_REGISTRY_RECORD
#endif

template<auto NodeAddress, auto NameAddress, unsigned FactoryAddress>
void RegisterGoalAction() {
    auto* const node = reinterpret_cast<RegisteredAction*>(NodeAddress.Address());
    auto* const entry = static_cast<volatile RegisteredAction*>(node);
    auto& head = *reinterpret_cast<RegisteredAction* volatile*>(NFS_AT(data_0090D8EC));
    entry->key = Named<decltype(HashString)>(&HashString)(
        reinterpret_cast<const char*>(NameAddress.Address()));
    auto* const previous = head;
    entry->create = CodeAddress<ActionFactory*>(FactoryAddress);
    entry->next = previous;
    head = node;
}
unsigned ReadToken(const unsigned& token) {
    return *static_cast<const volatile unsigned*>(&token);
}
bool ScoreAtLeast(const GoalAction* action, const unsigned& bestBits) {
    // Compare one candidate load against the raw saved word. C0 rejects
    // less and unordered without an extra x87 load or float-store rounding.
    unsigned short status;
    asm volatile("flds %1\n\tfcomps %2\n\tfnstsw %%ax"
                 : "=a"(status)
                 : "m"(*reinterpret_cast<const volatile float*>(&action->scoreBits)),
                   "m"(bestBits)
                 : "st");
    return (status & 0x100u) == 0;
}
}  // namespace

void Goal::AddActionArgument(const char*& name) {
    const char* volatile text = *static_cast<const char* const volatile*>(&name);
    void* const carried = owner;
    const unsigned key = HashName(text);
    GoalAction* action = nullptr;
    for (auto* link = *reinterpret_cast<RegisteredAction* volatile*>(
             NFS_AT(data_0090D8EC));
         link != nullptr; link = link->next) {
        if (link->key == key) {
            action = link->create(&carried);
            break;
        }
    }
    // The physical name word becomes the list value cell, including the
    // original null-action path. The factory's owner cell stays separate.
    *static_cast<const char* volatile*>(&name) = reinterpret_cast<const char*>(action);
    action->name = text;
    action->nameHash = HashName(text);
    GoalActionNode* const where = actions.head;
    GoalActionNode* const previous = where->previous;
    using MakeNode = void* NFS_STDCALL(void*, void*, const void*);
    auto* const node = static_cast<GoalActionNode*>(
        CodeAt<MakeNode>(0x0041c3c0u)(where, previous, &name));
    Named<decltype(stl::ListIncsize)>(&stl::ListIncsize)(&actions, 1u);
    where->previous = node;
    node->previous->next = node;
}
void Goal::AddAction(const char* name) { AddActionArgument(name); }

void Goal::ChooseActionArgument(Goal* goal, const unsigned& token) {
    bool takeAny = false;
    unsigned bestBits = 0u;
    GoalAction* const current = goal->installed;
    if (current != nullptr) {
        takeAny = current->table->canYield(current);
        bestBits = goal->installed->scoreBits;
    }
    GoalAction* best = nullptr;
    GoalActionNode* const firstHead = goal->actions.head;
    GoalActionNode* node = firstHead->next;
    if (node == firstHead) return;
    do {
        GoalAction* const item = node->action;
        if (item != goal->installed) {
            unsigned volatile argument = ReadToken(token);
            if (item->table->canActivate(item, argument) &&
                (takeAny || ScoreAtLeast(item, bestBits))) {
                bestBits = item->scoreBits;
                best = item;
                takeAny = false;
            }
        }
        node = node->next;
    } while (node != goal->actions.head);
    if (best == nullptr) return;
    GoalAction* const previous = goal->installed;
    if (previous != nullptr) {
        unsigned volatile argument = ReadToken(token);
        previous->table->deactivate(previous, argument);
    }
    unsigned volatile argument = ReadToken(token);
    goal->installed = best;
    best->table->activate(best, argument);
}
void Goal::ChooseAction(unsigned token) { ChooseActionArgument(this, token); }
}  // namespace nfs::ai

// AIActionNone
NFS_BIND_CODE(0x00883de0, nfs::ai::RegisterGoalAction<
    NFS_COPY_LOCATION(data_0090D76C), NFS_COPY_LOCATION(rdata_00892BE0), 0x0041fb00u>);
NFS_DIAGNOSTIC_CODE(0x00883de0, nfs::ai::RegisterGoalAction<
    NFS_COPY_LOCATION(data_0090D76C), NFS_COPY_LOCATION(rdata_00892BE0), 0x0041fb00u>);
// AIActionTooDamaged
NFS_BIND_CODE(0x00883e20, nfs::ai::RegisterGoalAction<
    NFS_COPY_LOCATION(data_0090D7B4), NFS_COPY_LOCATION(tooDamagedActionName), 0x0041fc70u>);
NFS_DIAGNOSTIC_CODE(0x00883e20, nfs::ai::RegisterGoalAction<
    NFS_COPY_LOCATION(data_0090D7B4), NFS_COPY_LOCATION(tooDamagedActionName), 0x0041fc70u>);
// AIActionGetUnstuck
NFS_BIND_CODE(0x00883e60, nfs::ai::RegisterGoalAction<
    NFS_COPY_LOCATION(data_0090D7EC), NFS_COPY_LOCATION(getUnstuckActionName), 0x0041fdc0u>);
NFS_DIAGNOSTIC_CODE(0x00883e60, nfs::ai::RegisterGoalAction<
    NFS_COPY_LOCATION(data_0090D7EC), NFS_COPY_LOCATION(getUnstuckActionName), 0x0041fdc0u>);
// AIActionTraffic
NFS_BIND_CODE(0x00883ea0, nfs::ai::RegisterGoalAction<
    NFS_COPY_LOCATION(data_0090D6D8), NFS_COPY_LOCATION(trafficActionName), 0x0041ffd0u>);
NFS_DIAGNOSTIC_CODE(0x00883ea0, nfs::ai::RegisterGoalAction<
    NFS_COPY_LOCATION(data_0090D6D8), NFS_COPY_LOCATION(trafficActionName), 0x0041ffd0u>);
// AIActionPursuitOffRoad
NFS_BIND_CODE(0x00883ee0, nfs::ai::RegisterGoalAction<
    NFS_COPY_LOCATION(data_0090D700), NFS_COPY_LOCATION(rdata_00892C4C), 0x00420390u>);
NFS_DIAGNOSTIC_CODE(0x00883ee0, nfs::ai::RegisterGoalAction<
    NFS_COPY_LOCATION(data_0090D700), NFS_COPY_LOCATION(rdata_00892C4C), 0x00420390u>);
// AIActionHeliPursuit
NFS_BIND_CODE(0x00883f20, nfs::ai::RegisterGoalAction<
    NFS_COPY_LOCATION(data_0090D6C0), NFS_COPY_LOCATION(helicopterPursuitActionConstants, 0x4), 0x00421140u>);
NFS_DIAGNOSTIC_CODE(0x00883f20, nfs::ai::RegisterGoalAction<
    NFS_COPY_LOCATION(data_0090D6C0), NFS_COPY_LOCATION(helicopterPursuitActionConstants, 0x4), 0x00421140u>);
// AIActionHeliExit
NFS_BIND_CODE(0x00883f60, nfs::ai::RegisterGoalAction<
    NFS_COPY_LOCATION(data_0090D88C), NFS_COPY_LOCATION(helicopterExitActionName), 0x004212f0u>);
NFS_DIAGNOSTIC_CODE(0x00883f60, nfs::ai::RegisterGoalAction<
    NFS_COPY_LOCATION(data_0090D88C), NFS_COPY_LOCATION(helicopterExitActionName), 0x004212f0u>);
// AIActionHeadOnRam
NFS_BIND_CODE(0x00883fa0, nfs::ai::RegisterGoalAction<
    NFS_COPY_LOCATION(data_0090D748), NFS_COPY_LOCATION(rdata_00892CC4), 0x00421480u>);
NFS_DIAGNOSTIC_CODE(0x00883fa0, nfs::ai::RegisterGoalAction<
    NFS_COPY_LOCATION(data_0090D748), NFS_COPY_LOCATION(rdata_00892CC4), 0x00421480u>);
// AIActionRam
NFS_BIND_CODE(0x00883fe0, nfs::ai::RegisterGoalAction<
    NFS_COPY_LOCATION(data_0090D804), NFS_COPY_LOCATION(rdata_00892C98), 0x004217a0u>);
NFS_DIAGNOSTIC_CODE(0x00883fe0, nfs::ai::RegisterGoalAction<
    NFS_COPY_LOCATION(data_0090D804), NFS_COPY_LOCATION(rdata_00892C98), 0x004217a0u>);
// AIActionStopShort
NFS_BIND_CODE(0x00884020, nfs::ai::RegisterGoalAction<
    NFS_COPY_LOCATION(data_0090D8A4), NFS_COPY_LOCATION(rdata_00892C74), 0x004281b0u>);
NFS_DIAGNOSTIC_CODE(0x00884020, nfs::ai::RegisterGoalAction<
    NFS_COPY_LOCATION(data_0090D8A4), NFS_COPY_LOCATION(rdata_00892C74), 0x004281b0u>);
// AIActionSpline
NFS_BIND_CODE(0x00884060, nfs::ai::RegisterGoalAction<
    NFS_COPY_LOCATION(data_0090D790), NFS_COPY_LOCATION(rdata_00892FF8), 0x004219f0u>);
NFS_DIAGNOSTIC_CODE(0x00884060, nfs::ai::RegisterGoalAction<
    NFS_COPY_LOCATION(data_0090D790), NFS_COPY_LOCATION(rdata_00892FF8), 0x004219f0u>);
// AIActionStrafe
NFS_BIND_CODE(0x008840a0, nfs::ai::RegisterGoalAction<
    NFS_COPY_LOCATION(data_0090D654), NFS_COPY_LOCATION(rdata_00893008), 0x00421b50u>);
NFS_DIAGNOSTIC_CODE(0x008840a0, nfs::ai::RegisterGoalAction<
    NFS_COPY_LOCATION(data_0090D654), NFS_COPY_LOCATION(rdata_00893008), 0x00421b50u>);
// AIActionAirborne
NFS_BIND_CODE(0x008840e0, nfs::ai::RegisterGoalAction<
    NFS_COPY_LOCATION(data_0090D7D4), NFS_COPY_LOCATION(rdata_00892C24), 0x00428220u>);
NFS_DIAGNOSTIC_CODE(0x008840e0, nfs::ai::RegisterGoalAction<
    NFS_COPY_LOCATION(data_0090D7D4), NFS_COPY_LOCATION(rdata_00892C24), 0x00428220u>);
// AIActionJackKnife
NFS_BIND_CODE(0x00884120, nfs::ai::RegisterGoalAction<
    NFS_COPY_LOCATION(data_0090D6F4), NFS_COPY_LOCATION(rdata_00893018), 0x00428290u>);
NFS_DIAGNOSTIC_CODE(0x00884120, nfs::ai::RegisterGoalAction<
    NFS_COPY_LOCATION(data_0090D6F4), NFS_COPY_LOCATION(rdata_00893018), 0x00428290u>);
// AIActionStaticRoadBlock
NFS_BIND_CODE(0x00884160, nfs::ai::RegisterGoalAction<
    NFS_COPY_LOCATION(data_0090D724), NFS_COPY_LOCATION(rdata_00892CE8), 0x00421fb0u>);
NFS_DIAGNOSTIC_CODE(0x00884160, nfs::ai::RegisterGoalAction<
    NFS_COPY_LOCATION(data_0090D724), NFS_COPY_LOCATION(rdata_00892CE8), 0x00421fb0u>);
// AIActionRace
NFS_BIND_CODE(0x008841a0, nfs::ai::RegisterGoalAction<
    NFS_COPY_LOCATION(data_0090D6CC), ::nfs::ai::dispatch::kRaceActionFactoryName, 0x0042ef20u>);
NFS_DIAGNOSTIC_CODE(0x008841a0, nfs::ai::RegisterGoalAction<
    NFS_COPY_LOCATION(data_0090D6CC), ::nfs::ai::dispatch::kRaceActionFactoryName, 0x0042ef20u>);

NFS_BIND_CODE(0x0041fa50, nfs::ai::AlwaysYields<nfs::ai::YieldingAction::None>);
NFS_DIAGNOSTIC_CODE(0x0041fa50, nfs::ai::AlwaysYields<nfs::ai::YieldingAction::None>);

NFS_BIND_CODE(0x00421950, nfs::ai::AlwaysYields<nfs::ai::YieldingAction::Spline>);
NFS_DIAGNOSTIC_CODE(0x00421950, nfs::ai::AlwaysYields<nfs::ai::YieldingAction::Spline>);

NFS_BIND_CODE(0x00421ab0, nfs::ai::AlwaysYields<nfs::ai::YieldingAction::Strafe>);
NFS_DIAGNOSTIC_CODE(0x00421ab0, nfs::ai::AlwaysYields<nfs::ai::YieldingAction::Strafe>);
