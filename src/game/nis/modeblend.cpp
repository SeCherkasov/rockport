#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/nis/modeblend_storage.h"
#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/current_sound_ai.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/nis/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
unsigned char NFS_THISCALL SoundAI_IsHighIntensity(void* self);
}  // namespace nfs::audio
namespace nfs::math {
float NFS_THISCALL AverageAndClamp(void* self, float sample);
}  // namespace nfs::math
namespace nfs::nis {
}  // namespace nfs::nis



// Review the timers and pick a mode, one function at 0x0071B4E0, and the twin
// of 0x0071B740 next door: same object, same shared record at 0x00993CC8, same
// clock at 0x00925AE8, same posting through slot 0x0C of the object's table.
// Where the other one only posts, this one also drives the share at +0x28 --
// three passes through the running average at 0x00700DB0 and a fixed value at
// every exit.
//
// `mov esi,ecx` at 0x0071B4E2 with nothing having written ecx before it, and a
// bare `ret` on every one of the six exits, so it is thiscall with no stack
// arguments and it answers nothing.
//
// The stores to +0x0C at 0x0071B501 and 0x0071B508 are both the original's, and
// the second undoes the first: the increment is written and then overwritten by
// the value read before it, which is what `x = x++` compiles to. Transcribed as
// it stands.
//
// Every comparison is read from its mask. Mask 0x41 with `jne` (0x0071B535,
// 0x0071B54D, 0x0071B67E, 0x0071B696, 0x0071B719) is a test for zero, so only
// "above" clears it and the sense is `x > bound` with a NaN refused; with `je`
// (0x0071B599, 0x0071B709) it is the same test with the branches swapped. Mask
// 0x5 with `jp` (0x0071B4F6, 0x0071B5D8, 0x0071B60B, 0x0071B6D4) leaves `x <
// bound` on the fall-through, again refusing a NaN. Mask 0x1 with `jne` at
// 0x0071B574 takes C0 alone, which throws "unordered" out with "below" and
// leaves an ordinary `x >= bound`.
//
// The clock is read once, at 0x0071B652, and the two elapsed times below it are
// both measured from that one word -- so it is named rather than read twice.
//
// +0x28 is written with immediate words and read as a float, which is the pair
// `make types` is about, so the word writes go in through `StoreWord`.
//
// 0x00700DB0 and 0x00701510 are ours and go through `CodeAt`: a call by name
// would reach our copy even on an address the module has yielded to a
// neighbouring plugin. 0x00715B90 is still the game's; it answers a float in
// st(0) which 0x0071B603 compares without storing first, so it is taken as
// `long double` -- naming it `float` would round the answer before the original
// compares the raw one. Slot 0x60 of the participant's table answers a float
// the same way.
//
// Placed with its twin for the same reason: see modetimers.cpp on the record
// at 0x00993CC8.

namespace nfs::nis {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline long double Wide(float value) { return value; }

using MeasureFn = long double NFS_THISCALL(void* self);
using AverageFn = float NFS_THISCALL(void* self, float sample);
using ThresholdFn = unsigned char NFS_THISCALL(void* self);

using PostFn = void(NFS_THISCALL*)(void*, int);
using ShareFn = long double(NFS_THISCALL*)(void*);
using StateFn = int(NFS_THISCALL*)(void*);

inline long double Scaled(int elapsed) {
    return static_cast<long double>(elapsed) * Constant(NFS_AT_INT(sharedQuarterMillisecond));
}

inline void PostMode(void* self, int code) {
    At<PostFn>(At<void*>(self, 0x0), 0xc)(self, code);
}

}  // namespace

// 0x0071B4E0.
void NFS_THISCALL BlendModeTimers_71b4e0(void* self) {
    void* const shared = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));

    // 0x0071B4E4.
    int held = 0;
    if (At<float>(self, 0x24) < Constant(NFS_AT_INT(rdata_008B0E60))) {
        held = At<int>(self, 0xc);
        At<int>(self, 0xc) = held + 1;  // 0x0071B501, undone below
    }
    At<int>(self, 0xc) = held;  // 0x0071B508

    // 0x0071B50B.
    if (At<int>(shared, 0x1d4) == 2) {
        PostMode(self, 0x3e7);
        return;
    }

    // 0x0071B524. Three gates; past all three the share is taken to one and
    // the whole averaging block below is skipped. The participant is read
    // without a guard here, exactly as the original reads it.
    bool opened = false;
    if (Wide(At<float>(self, 0x44)) * Constant(NFS_AT_INT(earlySharedFloatOneEighth)) >
        At<float>(shared, 0x108)) {
        void* const participant = At<void*>(shared, 0x130);
        if (At<ShareFn>(At<void*>(participant, 0x0), 0x60)(participant) >
            Constant(NFS_AT_INT(sharedFloatHalf))) {
            if (::nfs::Named<ThresholdFn>(&::nfs::audio::SoundAI_IsHighIntensity)(shared) != 0) {
                ::nfs::StoreWord(self, 0x28, 0x3f800000u);  // 1.0
                opened = true;
            }
        }
    }

    if (!opened) {
        // 0x0071B569.
        if (At<float>(self, 0x28) >= Constant(NFS_AT_INT(sharedFloat0p93))) {
            ::nfs::StoreWord(self, 0x28, 0x3f4ccccdu);  // 0.8
        }

        // 0x0071B580. Three samples through the running average, whose answer
        // the original pops and drops each time.
        const float first =
            Wide(At<float>(self, 0x44)) * Constant(NFS_AT_INT(nisModeBlendCompletionRatio)) >
                    At<float>(shared, 0x108)
                ? 0.86f
                : 0.0f;
        ::nfs::Named<AverageFn>(&::nfs::math::AverageAndClamp)(self, first);

        // 0x0071B5B4.
        const float second =
            Scaled(NFS_OBJ(publishedWorldClockTicks) - At<int>(shared, 0x220)) <
                    Constant(NFS_AT_INT(rdata_008B0E6C))
                ? 0.86f
                : At<float>(self, 0x28);
        ::nfs::Named<AverageFn>(&::nfs::math::AverageAndClamp)(self, second);

        // 0x0071B5FC.
        const float third =
            ::nfs::CodeAt<MeasureFn>(0x00715b90u)(shared) <
                    Constant(NFS_AT_INT(rdata_008B0E6C))
                ? 0.86f
                : At<float>(self, 0x28);
        ::nfs::Named<AverageFn>(&::nfs::math::AverageAndClamp)(self, third);
    }

    // 0x0071B62F. Here the participant is guarded.
    bool settled = false;
    void* const participant = At<void*>(shared, 0x130);
    if (participant != nullptr) {
        settled =
            At<StateFn>(At<void*>(participant, 0x0), 0x114)(participant) == 2;
    }

    // 0x0071B652. One reading of the clock serves both elapsed times below.
    const int clock = NFS_OBJ(publishedWorldClockTicks);

    if (At<int>(shared, 0x1d4) == 1 || settled) {
        // 0x0071B65E.
        if (Scaled(clock - At<int>(shared, 0x218)) > Constant(NFS_AT_INT(earlySharedFloatFour))) {
            if (Wide(At<float>(self, 0x44)) * Constant(NFS_AT_INT(sharedFloat0p35)) >
                At<float>(shared, 0x108)) {
                PostMode(self, 3);
            } else {
                PostMode(self, 2);
            }
            ::nfs::StoreWord(self, 0x28, 0x3f800000u);  // 1.0
            return;
        }
    }

    // 0x0071B6BF.
    if (At<int>(self, 0xc) != 0) {
        return;
    }

    if (Wide(At<float>(self, 0x44)) * Constant(NFS_AT_INT(sharedFloatHalf)) <
        At<float>(self, 0x34)) {
        PostMode(self, 0);
        ::nfs::StoreWord(self, 0x28, 0x3f266666u);  // 0.65
        return;
    }

    // 0x0071B6ED. Either enough time has passed since the shared stamp, or the
    // angle is past the wide one.
    if (Scaled(clock - At<int>(shared, 0x218)) > Constant(NFS_AT_INT(sharedFloatFive)) ||
        At<float>(self, 0x24) > Constant(NFS_AT_INT(rdata_008B0E50))) {
        PostMode(self, 0);
        ::nfs::StoreWord(self, 0x28, 0x3f266666u);  // 0.65
    }
}

}  // namespace nfs::nis

NFS_BIND_CODE(0x0071b4e0, nfs::nis::BlendModeTimers_71b4e0);
NFS_DIAGNOSTIC_CODE(0x0071b4e0, nfs::nis::BlendModeTimers_71b4e0);
