#pragma once

#include "game/math/calculation.h"

namespace nfs::sim {
struct NativeSchedulerWorker {
    void* context;
    void (*destroy)(NativeSchedulerWorker*, unsigned flags);
    void (*runPhase)(NativeSchedulerWorker*, unsigned tick, unsigned phase);
};

// Required bindings for online time, event delivery, and concrete schedule
// workers. These are the same calls made by the legacy scheduler owner.
struct NativeSchedulerServices {
    NativeSchedulerWorker* (*createWorker)(int listCount, unsigned identity);
    unsigned (*onlineMode)();
    unsigned (*networkElapsed)();
    unsigned char (*networkStateAllows)();
    void (*relayIfPending)();
    unsigned char (*reducedCatchUpBudget)();
    void (*drainEvents)();
};
struct SchedulerWorkerNode {
    SchedulerWorkerNode* next;
    SchedulerWorkerNode* previous;
    NativeSchedulerWorker* worker;
};
struct SchedulerWorkerList {
    SchedulerWorkerNode* sentinel;
    unsigned size;
    void Append(NativeSchedulerWorker*);
    void Erase(SchedulerWorkerNode*);
};

struct Scheduler {
    NativeSchedulerWorker* workers[4];
    SchedulerWorkerList* taskList;
    unsigned stamp;
    float elapsed;
    float carry;
    float step;
    unsigned char singleStep;
    unsigned char unk_25;
    unsigned char unk_26[2];
    unsigned tick;
    const NativeSchedulerServices* services;

    static Scheduler* Construct(void*, unsigned stepBits, const NativeSchedulerServices&);
    static void Create(unsigned stepBits, const NativeSchedulerServices&);
    static void Shutdown();
    void Destroy();
    unsigned ReadStamp();
    void ResetClock(unsigned);
    void SetStep(float);
    unsigned OfflineFrameSteps(float frameElapsed);
    unsigned OfflineFrameSteps(float frameElapsed, float& animationSeconds);
    // 642E60 consumes completed-frame wall-clock publication, in .25ms ticks.
    unsigned OfflineFrameStepsAt(unsigned wallClockTicks, float& animationSeconds);
    math::Calculation Advance(bool forceFourSteps);
    void Run(unsigned steps);

  private:
    unsigned AccumulateFrame(float);
    unsigned LimitCatchUp(unsigned);
    void RunWorkers(unsigned);
    void RunFixedStep();
    void FinishFrame();
};
Scheduler* CurrentScheduler();
} // namespace nfs::sim
