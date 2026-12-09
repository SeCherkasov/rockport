#include "core/hook.h"
#include "core/original.h"
#include <bit>
#include <cstring>
#include "game/sim/tasks/simtask.h"
#include "game/sim/tasks/callback_capture.h"
#include "game/runtime/frame.h"
#include "game/sim/system.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/original_data/objects.h"



// SimTask, zSim.obj.

namespace nfs::sim {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x006E8E90. The retail label callback is a single caller-cleaned RET.
__attribute__((naked, noipa)) void SimTask::IgnoreDebugLabel(void*, const char*) {
    asm volatile("ret");
}

// Keep this boundary: inlining into the float ABI entry lets GCC eagerly
// load both incoming floats before the task-enabled gate.
__attribute__((noinline)) void SimTask::RunEncoded(unsigned amountBits, unsigned weightBits) {
    const unsigned mode = flags;
    if (((mode >> 4) & 1u) != 0) {
        return;
    }
    if (period <= NFS_OBJ(sharedFloatZero)) {
        return;
    }

    if ((mode & 0xfu) == 0) {
        const float fraction = period < 1.0f
            ? game::SimulationTaskFraction(period, game::SimulationRefreshRate()) : period;
        const float reached = progress + fraction;
        progress = reached;
        if (!(reached >= NFS_OBJ(sharedUnitAndBaseInterface, .unity))) {
            return;
        }
        void* const sink = receiver;
        void** const table = *reinterpret_cast<void***>(sink);
        if (callback_capture::Enabled()) {
            callback_capture::Invoke(
                reinterpret_cast<callback_capture::Callback>(table[1]), sink,
                reinterpret_cast<void*>(identifier), std::bit_cast<float>(amountBits) / fraction,
                0u);
        } else {
            reinterpret_cast<void NFS_THISCALL (*)(void*, void*, float)>(table[1])(
                sink, reinterpret_cast<void*>(identifier), std::bit_cast<float>(amountBits) / fraction);
        }
        progress =
            progress - NFS_OBJ(sharedUnitAndBaseInterface, .unity);
        return;
    }

    if ((mode & 0xfu) != 1) {
        return;
    }
    const float weight = std::bit_cast<float>(weightBits);
    if (!(weight > NFS_OBJ(sharedFloatZero))) {
        return;
    }

    const float reached = progress + game::SimulationTaskFrameProgress(
        period, period < 1.0f ? SimSystem::TaskFrameSeconds() : 0.0f);
    progress = reached;
    const float total = weight + accumulated;
    accumulated = total;
    if (!(reached >= NFS_OBJ(sharedUnitAndBaseInterface, .unity))) {
        return;
    }
    void* const sink = receiver;
    void** const table = *reinterpret_cast<void***>(sink);
    if (callback_capture::Enabled()) {
        callback_capture::Invoke(
            reinterpret_cast<callback_capture::Callback>(table[1]), sink,
            reinterpret_cast<void*>(identifier), total, 1u);
    } else {
        reinterpret_cast<void NFS_THISCALL (*)(void*, void*, float)>(table[1])(
            sink, reinterpret_cast<void*>(identifier), total);
    }
    accumulated = 0.0f;
    progress = progress - NFS_OBJ(sharedUnitAndBaseInterface, .unity);
    // A slow rendered frame can cover several nominal task intervals. Deliver
    // its complete elapsed payload once and bound phase below one interval.
    // Do not discard a nearly due interval at non-integral render/tick ratios.
    if (period < 1.0f && progress >= 1.0f) progress = 0x1.fffffep-1f;
}


void NFS_THISCALL SimTask_Run(void* self, float amount, float weight) {
    unsigned amountBits;
    unsigned weightBits;
    std::memcpy(&amountBits, &amount, sizeof(amountBits));
    std::memcpy(&weightBits, &weight, sizeof(weightBits));
    static_cast<SimTask*>(self)->RunEncoded(amountBits, weightBits);
}
}  // namespace nfs::sim
NFS_BIND_CODE(0x006ecd90, nfs::sim::SimTask_Run);
NFS_DIAGNOSTIC_CODE(0x006ecd90, nfs::sim::SimTask_Run);
