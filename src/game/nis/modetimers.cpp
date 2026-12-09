#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/current_sound_ai.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/nis/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
float NFS_THISCALL AverageAndClamp(void* self, float sample);
}  // namespace nfs::math
namespace nfs::message {
void NFS_THISCALL Start_700e80(void* self);
}  // namespace nfs::message
namespace nfs::nis {
}  // namespace nfs::nis



// Review the timers and pick a mode, one function at 0x0071B740.
//
// `mov esi,ecx` at 0x0071B742 with nothing having written ecx before it, and a
// bare `ret` on every one of the five exits, so it is thiscall with no stack
// arguments and it answers nothing -- its caller, 0x0071F4A0, reads no eax.
//
// The object it works on carries a counter at +0x0C, two angles at +0x24 and
// +0x34, two rates at +0x44 and +0x48, a share at +0x28 and a stamp at +0x1C.
// The shared record at 0x00993CC8 carries the run's own stamp at +0x220, a
// threshold at +0x108, the mode at +0x1D4 and the participant at +0x130. The
// clock is the word at 0x00925AE8, and every elapsed time is that word less a
// stamp, taken through `fild` and scaled by 0.00025.
//
// The mode is posted through slot 0x0C of the object's own table with one of
// four codes -- 0x3E7, 1, 3 and 0 -- and each posting is the last thing the
// function does.
//
// Every comparison is transcribed from its mask, and the three that appear here
// do not agree about an unordered pair. Mask 0x41 with `jne` (0x0071B776,
// 0x0071B81D, 0x0071B831, 0x0071B86D, 0x0071B8B0, 0x0071B8FB, 0x0071B92C) is a
// test for zero: only "above" leaves it clear, so the sense that survives is a
// plain `x > bound` with a NaN refused. Mask 0x5 with `jp` (0x0071B756,
// 0x0071B7ED, 0x0071B847) sends "above", "equal" and "unordered" one way
// together, leaving `x < bound` on the other, again with a NaN refused. Mask
// 0x5 with `jnp` (0x0071B7A0, 0x0071B7DC) is that same test with the branches
// swapped, so it is still `x < bound` -- what changes is which side the code
// falls into.
//
// The two stores to +0x0C at 0x0071B761 and 0x0071B76B are both the original's,
// and the second undoes the first: the increment is written and then overwritten
// by the value that was read before it. That is what `x = x++` compiles to, and
// it is transcribed as it stands rather than tidied away -- the net effect is
// that +0x0C keeps its old value on the one path and takes nought on the other.
//
// 0x00700DB0 is ours (fields.cpp), so it goes through `CodeAt`: a call by name
// would reach our copy even on an address the module has yielded to a
// neighbouring plugin. 0x00700E80 and 0x00715B90 are still the game's. The
// second answers a float in st(0) -- 0x0071B7E5 compares it without storing it
// first -- so it is taken as `long double`: naming it `float` would ask GCC to
// round the answer before the comparison the original makes on the raw one.
//
// The last exit is a tail jump (0x0071B782), which is a call and an immediate
// return: the target takes no stack arguments, so the stack it sees is the
// same either way.
//
// The shared record at 0x00993CC8 is what places it: of the bodies we have
// already restored that touch it, thirty-four are in nis/ against five in
// everything else put together, and the caller at 0x0071F4A0 carries the
// string 'Control'.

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

using StepFn = void NFS_THISCALL(void* self);
using MeasureFn = long double NFS_THISCALL(void* self);
using AverageFn = float NFS_THISCALL(void* self, float sample);

// Slot 0x0C of the object's table takes a mode code; slots 0x30 and 0x114 of
// the participant's answer a flag and a state. Real tables, so ecx carries the
// object.
using PostFn = void(NFS_THISCALL*)(void*, int);
using FlagFn = bool(NFS_THISCALL*)(void*);
using StateFn = int(NFS_THISCALL*)(void*);

// 0x00925AE8 less a stamp, through `fild` and by 0.00025.
inline long double Since(int stamp) {
    return static_cast<long double>(NFS_OBJ(publishedWorldClockTicks) - stamp) *
           Constant(NFS_AT_INT(sharedQuarterMillisecond));
}

inline void PostMode(void* self, int code) {
    At<PostFn>(At<void*>(self, 0x0), 0xc)(self, code);
}

}  // namespace

// 0x0071B740.
void NFS_THISCALL ReviewModeTimers_71b740(void* self) {
    void* const shared = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));

    // 0x0071B744. Below the angle the counter is read and put back one higher,
    // and then put back as it was; above it the field takes nought.
    int held = 0;
    if (At<float>(self, 0x24) < Constant(NFS_AT_INT(rdata_008B0E60))) {
        held = At<int>(self, 0xc);
        At<int>(self, 0xc) = held + 1;  // 0x0071B761, undone below
    }
    At<int>(self, 0xc) = held;  // 0x0071B76B

    // 0x0071B76E. Past the far rate there is nothing to review.
    if (At<float>(self, 0x48) > Constant(NFS_AT_INT(rdata_008B0E74))) {
        ::nfs::Named<StepFn>(&::nfs::message::Start_700e80)(self);
        return;
    }

    // 0x0071B787. One when half the rate still falls short of the angle.
    const float sample = Wide(At<float>(self, 0x44)) *
                                 Constant(NFS_AT_INT(sharedFloatHalf)) <
                         At<float>(self, 0x34)
                             ? 1.0f
                             : 0.0f;
    ::nfs::Named<AverageFn>(&::nfs::math::AverageAndClamp)(self, sample);

    // 0x0071B7B8. Early in the run, or while the measure is still small, the
    // share is held at a quarter. The first test short-circuits the call, as
    // the original's jump does.
    if (Since(At<int>(shared, 0x220)) < Constant(NFS_AT_INT(earlySharedFloatTwo)) ||
        ::nfs::CodeAt<MeasureFn>(0x00715b90u)(shared) <
            Constant(NFS_AT_INT(earlySharedFloatTwo))) {
        // 0x0071B7F2 stores the bits of a quarter as a word; +0x28 is read as
        // a float below, so the word goes in as bytes.
        ::nfs::StoreWord(self, 0x28, 0x3e800000u);
    }

    // 0x0071B7F9. Four gates in a row, all of which must be past before the
    // share is opened up and the stamp moved on.
    if (Since(At<int>(shared, 0x220)) > Constant(NFS_AT_INT(sharedFloatTen)) &&
        ::nfs::CodeAt<MeasureFn>(0x00715b90u)(shared) >
            Constant(NFS_AT_INT(sharedFloatTen)) &&
        Wide(At<float>(self, 0x44)) * Constant(NFS_AT_INT(sharedFloat0p8)) <
            At<float>(self, 0x34) &&
        Since(At<int>(self, 0x1c)) > Constant(NFS_AT_INT(sharedFloatTen))) {
        At<float>(self, 0x28) =
            Wide(At<float>(self, 0x28)) * Constant(NFS_AT_INT(rdata_008AF994));
        At<int>(self, 0x1c) = NFS_OBJ(publishedWorldClockTicks);
    }

    // 0x0071B886.
    if (At<int>(shared, 0x1d4) == 2) {
        PostMode(self, 0x3e7);
        return;
    }

    // 0x0071B89F. No guard on the participant here -- the original reads it
    // straight -- and one below, where it does guard.
    if (Wide(At<float>(self, 0x44)) * Constant(NFS_AT_INT(earlySharedFloatOneEighth)) >
        At<float>(shared, 0x108)) {
        void* const participant = At<void*>(shared, 0x130);
        if (At<FlagFn>(At<void*>(participant, 0x0), 0x30)(participant)) {
            PostMode(self, 1);
            return;
        }
    }

    // 0x0071B8D1.
    bool settled = false;
    void* const participant = At<void*>(shared, 0x130);
    if (participant != nullptr) {
        settled =
            At<StateFn>(At<void*>(participant, 0x0), 0x114)(participant) == 2;
    }

    if (Wide(At<float>(self, 0x44)) * Constant(NFS_AT_INT(earlySharedFloatOneEighth)) >
        At<float>(self, 0x34)) {
        if (At<int>(shared, 0x1d4) == 1 || settled) {
            PostMode(self, 3);
            return;
        }
    }

    // 0x0071B91A.
    if (At<int>(self, 0xc) == 0 &&
        At<float>(self, 0x24) > Constant(NFS_AT_INT(rdata_008B0E50))) {
        PostMode(self, 0);
    }
}

}  // namespace nfs::nis

NFS_BIND_CODE(0x0071b740, nfs::nis::ReviewModeTimers_71b740);
NFS_DIAGNOSTIC_CODE(0x0071b740, nfs::nis::ReviewModeTimers_71b740);
