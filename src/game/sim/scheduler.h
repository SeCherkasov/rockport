#pragma once

#if defined(__x86_64__)
#include "game/sim/native_scheduler.h"
#else
#include <cstddef>
#include "core/original.h"

namespace nfs::sim {

struct Schedule;

struct __attribute__((may_alias)) SchedulerWorkerNode {
    SchedulerWorkerNode* next;
    SchedulerWorkerNode* previous;
    Schedule* worker;
};

struct __attribute__((may_alias)) SchedulerWorkerList {
    unsigned unk_00;
    SchedulerWorkerNode* sentinel;
    unsigned size;

    static SchedulerWorkerNode* CreateSentinel()
        __attribute__((force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    static SchedulerWorkerNode* CreateNode(SchedulerWorkerNode* next,
                                           SchedulerWorkerNode* previous,
                                           const void* worker);
    SchedulerWorkerList* Initialize();
    unsigned Grow(unsigned count);
    unsigned InsertBefore(SchedulerWorkerNode* where, const void* worker);
    unsigned Append(const void* worker)
        __attribute__((force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    static SchedulerWorkerNode* NFS_STDCALL CreateNodeStorage(
        SchedulerWorkerNode* next, SchedulerWorkerNode* previous,
        const void* worker)
        __attribute__((force_align_arg_pointer, noipa,
                       optimize("no-optimize-sibling-calls")));
    template <unsigned Identity>
    static SchedulerWorkerList* NFS_THISCALL InitializeStorage(
        SchedulerWorkerList* list)
        __attribute__((no_icf, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    static unsigned NFS_THISCALL GrowStorage(SchedulerWorkerList* list,
                                            unsigned count)
        __attribute__((force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    static unsigned NFS_THISCALL InsertStorage(
        SchedulerWorkerList* list, SchedulerWorkerNode* where, const void* worker)
        __attribute__((force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    static unsigned NFS_THISCALL AppendStorage(SchedulerWorkerList* list,
                                              const void* worker)
        __attribute__((force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));

private:
    static SchedulerWorkerNode* CreateNodeBorrowed(
        SchedulerWorkerNode* const volatile* next,
        SchedulerWorkerNode* const volatile* previous,
        const void* const volatile* worker);
};

static_assert(sizeof(SchedulerWorkerNode) == 0xc);
static_assert(offsetof(SchedulerWorkerNode, next) == 0);
static_assert(offsetof(SchedulerWorkerNode, previous) == 4);
static_assert(offsetof(SchedulerWorkerNode, worker) == 8);
static_assert(sizeof(SchedulerWorkerList) == 0xc);
static_assert(offsetof(SchedulerWorkerList, sentinel) == 4);
static_assert(offsetof(SchedulerWorkerList, size) == 8);

// Fixed-step scheduler with an ordered ring of workers.
struct Scheduler {
    Schedule* workers[4];
    SchedulerWorkerList* taskList;
    unsigned stamp;  // Last admitted source stamp; subtraction wraps at 32 bits.
    float elapsed;   // Accumulated nonnegative frame time, rounded per frame.
    float carry;     // Fractional fixed steps retained between Advance calls.
    float step;      // Worker timestep, read again after callbacks for the return.
    unsigned char singleStep;
    unsigned char unk_25;
    unsigned char unk_26[2];
    unsigned tick;

    static Scheduler* Construct(void* storage, unsigned stepBits);
    static void Create(unsigned stepBits);
    static void Shutdown();
    void Destroy();
    unsigned ReadStamp();
    void ResetClock(unsigned stamp);
    void SetStep(float seconds);
    long double Advance(bool forceFourSteps);
    void Run(unsigned steps);

private:
    static constexpr unsigned kPhaseCount = 8u;

    void AppendWorker(Schedule* worker);
    unsigned AccumulateFrame(float frameElapsed);
    unsigned LimitCatchUp(unsigned requestedSteps);
    void RunWorkers(unsigned phase);
    void RunFixedStep();
    void FinishFrame();
};
static_assert(sizeof(Scheduler) == 0x2c);
static_assert(offsetof(Scheduler, workers) == 0);
static_assert(offsetof(Scheduler, taskList) == 0x10);
static_assert(offsetof(Scheduler, stamp) == 0x14);
static_assert(offsetof(Scheduler, elapsed) == 0x18);
static_assert(offsetof(Scheduler, carry) == 0x1c);
static_assert(offsetof(Scheduler, step) == 0x20);
static_assert(offsetof(Scheduler, singleStep) == 0x24);
static_assert(offsetof(Scheduler, tick) == 0x28);

Scheduler* CurrentScheduler();
}  // namespace nfs::sim
#endif
