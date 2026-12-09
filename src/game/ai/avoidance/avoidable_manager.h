#pragma once
#include "game/sim/activity.h"

namespace nfs::ai {

// Owns the scheduled avoidance pass; the sweep registry remains independent.
struct __attribute__((may_alias)) AvoidableManager {
    sim::SimActivity activity;
    void* volatile task;

    static AvoidableManager* Construct(void* storage);
    static void* Create(const volatile unsigned* actualArguments);
    unsigned Destroy();
    void* Delete(const volatile unsigned& actualFlags);
    unsigned OnTask(const volatile unsigned* actualArguments);

private:
    struct Construction;
    struct Destruction;
    static void ConstructBody(void* payload);
    static void UnwindConstruction(void* payload);
    static void DestroyBody(void* payload);
    static void UnwindDestruction(void* payload);
    void PublishTables();
    void RegisterTask(Construction& state);
    void DetachTask(Destruction& state);
};
static_assert(sizeof(AvoidableManager)==0x4c);
static_assert(offsetof(AvoidableManager, activity)==0);
static_assert(offsetof(AvoidableManager, task)==0x48);

void* NFS_THISCALL ConstructAvoidableManager_406560(void*,unsigned,unsigned,unsigned,unsigned);
}
