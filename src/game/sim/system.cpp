#if defined(__x86_64__)
#include "game/sim/clock.h"
#include "game/sim/system.h"
#include "game/runtime/frame.h"
#include <bit>
namespace nfs::sim {
namespace { game::SimulationTaskFrameClock taskFrameClock; }
float SimSystem::TaskFrameSeconds() { return taskFrameClock.elapsed; }
void SimSystem::ResetTaskFrameClock() { taskFrameClock = {}; }
void SimSystem::Update() {
    services->collectObjects();
    services->collectTasks();
    UpdateController();
    math::WithPrecision([&]<class Real> {
        const Real step = Real(timeScale) * std::bit_cast<float>(baseStepBits);
        volatile float rounded = static_cast<float>(step);
        stepBits = std::bit_cast<unsigned>(static_cast<float>(rounded));
        const unsigned frame = services->frameStamp();
        if (mode != 3 || step <= Real(0.000001f)) {
            simulationFrameState.frameStamp = frame;
            simulationFrameState.frameSeconds = 0.0f;
            ResetTaskFrameClock();
            return;
        }
        const unsigned ticker = services->readTicker();
        SimulationClock::AdvanceStep(stepBits);
        unsigned carried = 0u;
        const bool newFrame = simulationFrameState.frameStamp != frame;
        taskFrameClock.Advance(newFrame, std::bit_cast<float>(baseStepBits));
        Real base;
        if (newFrame) {
            carried = std::bit_cast<unsigned>(simulationFrameState.frameSeconds);
            base = Real(0.0f);
            simulationFrameState.frameStamp = frame;
        } else {
            base = simulationFrameState.frameSeconds;
        }
        volatile float elapsed = static_cast<float>(base + std::bit_cast<float>(stepBits));
        simulationFrameState.frameSeconds = elapsed;
        RunAllTasks(carried);
        const math::Calculation duration = services->secondsSinceReading(ticker);
        math::WithPrecision([&]<class ProfileReal> {
            volatile float spent = static_cast<float>(
                ProfileReal(duration) + simulationFrameState.profileSeconds);
            simulationFrameState.profileSeconds = spent;
        });
        ++simulationFrameState.callCount;
    });
}
}  // namespace nfs::sim
#else
#include "game/sim/clock.h"
#include "game/render/scene/render_frame_stamp.h"
#include "game/sim/system.h"
#include "game/sim/object_lists.h"
#include "game/sim/tasks/task_queue.h"
#include "game/time/clock.h"
#include "game/runtime/frame.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/original_data/objects.h"
#include <bit>
namespace nfs::frontend { long double SecondsSinceReading(unsigned); }
namespace nfs::sim {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
unsigned LoadWord(const void* base,unsigned offset) { unsigned word; __builtin_memcpy(&word,static_cast<const unsigned char*>(base)+offset,4); return word; }
game::SimulationTaskFrameClock taskFrameClock;
}
float SimSystem::TaskFrameSeconds() { return taskFrameClock.elapsed; }
void SimSystem::ResetTaskFrameClock() { taskFrameClock = {}; }
void SimSystem::Update() {
    CollectObjectLists();
    TaskQueue::Collect();

    UpdateController();

    const long double step =
        static_cast<long double>(timeScale) * std::bit_cast<float>(baseStepBits);
    volatile float rounded = step;
    stepBits = std::bit_cast<unsigned>(static_cast<float>(rounded));
    const unsigned frame = ::nfs::render::RenderFrameStamp();
    if (mode != 3 || step <= NFS_OBJ(rdata_008B01A4, .field_00)) {
        NFS_OBJ(bss_00988DE8) = frame;
        NFS_OBJ(bss_00988DEC) = 0.0f;
        ResetTaskFrameClock();
        return;
    }

    const unsigned ticker = time::ReadTicker();
    SimulationClock::AdvanceStep(stepBits);
    unsigned carried = 0u;
    long double base;
    const bool newFrame = NFS_OBJ(bss_00988DE8) != frame;
    taskFrameClock.Advance(newFrame, std::bit_cast<float>(baseStepBits));
    if (newFrame) {
        carried = LoadWord(reinterpret_cast<void*>(NFS_AT(bss_00988DEC)),0);
        base = NFS_OBJ(sharedFloatZero);
        NFS_OBJ(bss_00988DE8) = frame;
    } else {
        base = NFS_OBJ(bss_00988DEC);
    }
    volatile float elapsed = base + std::bit_cast<float>(stepBits);
    NFS_OBJ(bss_00988DEC) = elapsed;
    RunAllTasks(carried);
    volatile float spent =
        ::nfs::frontend::SecondsSinceReading(ticker) +
        NFS_OBJ(bss_009885E4);
    NFS_OBJ(bss_009885E4) = spent;
    ++Global<unsigned>(NFS_AT(bss_009885DC));
}
}  // namespace nfs::sim
namespace nfs::ai {
void NFS_THISCALL Update_6f6cf0(void* self) { static_cast<sim::SimSystem*>(self)->Update(); }
}
NFS_BIND_CODE(0x006f6cf0,nfs::ai::Update_6f6cf0);
NFS_DIAGNOSTIC_CODE(0x006f6cf0,nfs::ai::Update_6f6cf0);
#endif
