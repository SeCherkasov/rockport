#include "game/runtime/frame_timing_numeric.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/runtime/original_data/split_scalar_operands.h"
#include "game/net/sessions/online_manager_storage.h"
#include "game/runtime/frame_timing_storage.h"
#include "game/runtime/frame_time_limit.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/runtime/frame_time.h"
#include "game/runtime/frame.h"
#include "game/input/replay/session.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/numeric_primitives.h"
#include "core/original_data/shared/objects.h"

namespace nfs::race {
unsigned NFS_THISCALL Pending_735620(void* self);
}  // namespace nfs::race

namespace nfs::game {
namespace {

// NFS_OBJ deliberately uses the local access path as well as explicit reads.
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// Original 0x00653F60. The splash assembly also calls this leaf: read the
// full word into EAX without changing any other register or flags.
__attribute__((naked, noipa)) unsigned ReadVideoTimingMode() {
    asm volatile("movl %0, %%eax\n\tret"
        : : "m"(*reinterpret_cast<const volatile unsigned*>(NFS_AT(videoTimingMode))) : "eax");
}

// Original 0x00661280. Keep the sum's float store, the wide clamp product,
// both _ftol conversions and the carried remainder's float store in order.
void PrepareFrameTime(float step) {
    struct Services final : FrameTimeServices {
        bool Playing() override { return replay::CurrentSession().IsPlaying(); }
        unsigned ReadReplay(unsigned bits, unsigned op) override {
            return replay::CurrentSession().Read(bits, op);
        }
        bool Pending() override { return race::Pending_735620(&NFS_OBJ(onlineManagerStorage)) != 0; }
        float BudgetScale() override {
            return ReadVideoTimingMode() == 0u ? NFS_OBJ(sharedFloat0p02)
                : SimulationBudgetStep(NFS_OBJ(sharedFloatOneSixtieth),
                                       SimulationFrameTime(NFS_OBJ(sharedFloatOneSixtieth)));
        }
        float Limit() override { return __builtin_bit_cast(float, ::nfs::runtime::FrameTimeLimitBits()); }
        void Record(unsigned ticks, unsigned frame) override { replay::CurrentSession().RecordFrame(ticks, frame); }
    } services;
    PrepareFrameTicks(step, GameFrameNumber(), NFS_OBJ(bss_00925964),
                      ElapsedFrameTicks(), ElapsedFrameSeconds(), services);
}

}  // namespace nfs::game

NFS_BIND_CODE(0x00661280, nfs::game::PrepareFrameTime);
NFS_DIAGNOSTIC_CODE(0x00661280, nfs::game::PrepareFrameTime);
