#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::ai {
struct GoalAction;
struct GoalEntries;
struct GoalLifecycleEntries;
enum class GoalProfile {
    Idle, Traffic, TrafficDamage, ConditionalTraffic, Recovery,
    Pursuit, PursuitVariant2, PursuitVariant3, OffsetRace, Stop, Race,
    HelicopterPursuit, HelicopterExit, RaceRecovery
};
struct __attribute__((may_alias)) GoalActionNode {
    GoalActionNode* volatile next;
    GoalActionNode* volatile previous;
    GoalAction* volatile action;
};
struct __attribute__((may_alias)) GoalActionList {
    unsigned unknown00;
    GoalActionNode* volatile head;
    unsigned volatile size;
};

// The common goal prefix; derived goals retain their separate state.
struct __attribute__((may_alias)) Goal {
    unsigned volatile vtable;
    GoalAction* volatile installed;
    GoalActionList actions;
    void* volatile owner;

    static Goal* Initialize(void* storage, void* owner, GoalProfile profile);
    void Destroy();
    void DestroyAs(GoalProfile profile);
    static Goal* NFS_THISCALL Delete(Goal* self, unsigned flags)
        __attribute__((naked, noipa));
    template<GoalProfile Profile>
    static Goal* NFS_THISCALL DeleteAs(Goal* self, unsigned flags);

    void AddAction(const char* name);
    void ChooseAction(unsigned token);
    // Each virtual action callback can observe the original token cell.
    static void NFS_THISCALL ChooseActionEntry(Goal*, unsigned)
        __attribute__((naked, noipa));

private:
    friend struct GoalEntries;
    friend struct GoalLifecycleEntries;
    Goal* InitializeArgument(const unsigned& owner, GoalProfile profile);
    void AddActionArgument(const char*& name);
    static void ChooseActionArgument(Goal*, const unsigned& token)
        __attribute__((noipa, force_align_arg_pointer));
};
// Only the conditional-traffic goal has a proven extra word.
struct __attribute__((may_alias)) ConditionalTrafficGoal {
    Goal base;
    unsigned volatile unknown18;
};
static_assert(sizeof(ConditionalTrafficGoal) == 0x1c);
static_assert(sizeof(GoalActionList) == 12);
static_assert(sizeof(GoalActionNode) == 12);
static_assert(offsetof(Goal, installed) == 4);
static_assert(offsetof(Goal, actions) == 8);
static_assert(offsetof(Goal, owner) == 0x14);
static_assert(sizeof(Goal) == 0x18);
}  // namespace nfs::ai
