#include "game/runtime/flow/manager.h"
#if defined(__linux__)
#include "core/log.h"
#endif
#include "game/camera/controllers/cameraai_director.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::camera {
namespace {

using RawWord = unsigned __attribute__((may_alias));

template<class T> T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

#if defined(__linux__)
// Temporary pursuit-moment witness. Sum positive finite dt in integer Q32
// seconds, leaving the game's x87 values, rounding and exception state alone.
void TracePursuit479de0(void* self, unsigned before, unsigned decremented,
                       unsigned after, unsigned dt, unsigned held, unsigned blendBefore) {
    static void* active = nullptr;
    static unsigned records = 0, frames = 0, lastAction = 0, phases = 0;
    static unsigned long long sumDtQ32 = 0;
    if (records >= 64) return;
    const bool positive = before != 0 && before < 0x7f800000u;
    if (!active && !positive) return;
    const bool start = positive && active != self;
    if (start) {
        active = self; frames = 0; phases = 0; sumDtQ32 = 0;
        lastAction = At<unsigned>(self, 0x18);
    }
    if (active != self) return;
    ++frames;
    if (!held && positive && dt < 0x7f800000u) {
        const unsigned exponent = dt >> 23;
        const unsigned long long mantissa = (dt & 0x7fffffu) | 0x800000u;
        if (exponent >= 118 && exponent <= 150)
            sumDtQ32 += mantissa << (exponent - 118);
        else if (exponent >= 95 && exponent < 118)
            sumDtQ32 += mantissa >> (118 - exponent);
    }
    const bool finish = after == 0 || after >= 0x80000000u;
    const unsigned action = At<unsigned>(self, 0x18);
    const bool changed = action != lastAction;
    if (start || finish || (changed && phases < 3)) {
        ++records; if (changed) ++phases;
        ::nfs::LogInfo("Pursuit camera: event=%s director=%p frame=%u action=%08x beforeBits=%08x decrementedBits=%08x afterBits=%08x dtBits=%08x held=%u sumDtQ32=%llu blendBeforeBits=%08x blendBits=%08x reason=%s",
            finish ? "finish" : start ? "start" : "action", self, frames,
            action, before, decremented, after, dt, held, sumDtQ32,
            blendBefore, At<unsigned>(self, 0x2c0), finish ?
                (decremented == 0 || decremented >= 0x80000000u ? "countdown" : "select-reset") : "update");
    }
    lastAction = action;
    if (finish) active = nullptr;
}
#endif

using Paused = unsigned char NFS_THISCALL(void*);
using Poke = void();
using Held = unsigned char(int);

void RunCountdown(volatile float& countdown, const volatile float& elapsed) {
    const volatile float& zero =
        *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero));
    // 479DF1..E0E / 479E27..44: separate comparisons and live S+4 reads.
    asm volatile("flds %[timer]\n\tfcomps %[zero]\n\tfnstsw %%ax\n\t"
                 "test $0x41,%%ah\n\tjne 1f\n\tflds %[timer]\n\t"
                 "fsubs %[elapsed]\n\tfstps %[timer]\n\t1:"
                 : [timer] "+m"(countdown)
                 : [zero] "m"(zero), [elapsed] "m"(elapsed)
                 : "ax", "cc", "st", "memory");
}

} // namespace

CameraDirectorAction* CameraAI_Director::Advance(const volatile float& elapsed) {
    if (CodeAt<Paused>(0x0064b680u)(reinterpret_cast<void*>(NFS_AT(publishedGameFlow))) == 0)
        RunCountdown(shotCountdown, elapsed);
    CodeAt<Poke>(0x00516e10u)();
#if defined(__linux__)
    const unsigned momentBefore = At<unsigned>(this, 0x2b4);
    const unsigned momentBlendBefore = At<unsigned>(this, 0x2c0);
#endif
    const unsigned char held = CodeAt<Held>(0x00525b20u)(1);
    if (held == 0) RunCountdown(blendCountdown, elapsed);
#if defined(__linux__)
    const unsigned momentDecremented = At<unsigned>(this, 0x2b4);
#endif
    SelectAction();
#if defined(__linux__)
    const unsigned rawElapsed = *reinterpret_cast<const volatile RawWord*>(&elapsed);
    TracePursuit479de0(this, momentBefore, momentDecremented,
        At<unsigned>(this, 0x2b4), rawElapsed, held, momentBlendBefore);
#endif
    if (action != nullptr && MatchesShot(this,
        reinterpret_cast<const char*>(NFS_AT(rdata_00894C1C,
            offsetof(copy::Rdata_00894C1C, field_04))))) {
        CameraDirectorAction* const target = action;
        const unsigned word = carriedWord;
        asm volatile("" ::: "memory");
        const CameraDirectorActionTable* const callbacks = target->callbacks;
        callbacks->carry(target, word);
    }
    return action;
}

__attribute__((noipa)) CameraDirectorAction* CameraAI_Director::AdvanceFrame(
    CameraAI_Director* director, const volatile float* elapsed) {
    return director->Advance(*elapsed);
}

__attribute__((naked, noipa)) void NFS_THISCALL CameraAI_Director_Update(
    [[maybe_unused]] void* self, [[maybe_unused]] float elapsed) {
    // Keep the original elapsed cell for both timer reads and the final slot4 tail.
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[advance]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\ttest %%eax,%%eax\n\t"
                 "jz 1f\n\tmov %%eax,%%ecx\n\tmov (%%ecx),%%edx\n\tjmp *4(%%edx)\n\t"
                 "1:\n\tret $4"
                 :: [advance] "i"(&CameraAI_Director::AdvanceFrame) : "memory");
}

} // namespace nfs::camera

NFS_BIND_CODE(0x00479DE0, nfs::camera::CameraAI_Director_Update);
NFS_DIAGNOSTIC_CODE(0x00479DE0, nfs::camera::CameraAI_Director_Update);
