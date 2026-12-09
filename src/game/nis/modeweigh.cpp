#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/current_sound_ai.h"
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



// Weigh the timers and pick a mode, one function at 0x0071B1A0.
//
// It is the third of the three bodies the dispatch at 0x0071F4A0 chooses
// between -- 0x0071B1A0, 0x0071B4E0 and 0x0071B740 -- and it is built like its
// two neighbours: thiscall with nothing on the stack (`mov esi,ecx` at
// 0x0071B1AC with nothing having written ecx), a bare `ret` on every one of
// its eight exits, and no answer read by the caller.
//
// The object carries a counter at +0x0C, a stamp at +0x18, two angles at +0x24
// and +0x34, a share at +0x28, a held flag at +0x40 and two rates at +0x44 and
// +0x48. The shared record behind 0x00993CC8 carries a threshold at +0x108, a
// state at +0x138, the mode at +0x1D4, two stamps at +0x218 and +0x220 and the
// participant at +0x130. The clock is the word at 0x00925AE8 and every elapsed
// time is that word less a stamp, taken through `fild` and scaled by 0.00025 --
// the same shape the two neighbours have.
//
// -- the comparisons --------------------------------------------------------
//
// Every branch here is transcribed from its mask rather than from the look of
// the jump, and three masks appear:
//
//   mask 0x41 with `jne` (0x0071B202, 0x0071B2D4, 0x0071B367, 0x0071B3DF,
//   0x0071B400, 0x0071B446) leaves the branch clear only on "above", so what
//   survives is `x > bound` with an unordered pair refused;
//
//   mask 0x41 with `je` (0x0071B330) is that same test with the two arms
//   swapped -- "above" is the arm that takes the jump;
//
//   mask 0x5 with `jp` (0x0071B263, 0x0071B296, 0x0071B2E9, 0x0071B3AB,
//   0x0071B470, 0x0071B498, 0x0071B4B8) sends "above", "equal" and "unordered"
//   one way together and leaves `x < bound` on the other; mask 0x5 with `jnp`
//   (0x0071B1DB, 0x0071B227) is the same test with the arms swapped.
//
// -- the counter ------------------------------------------------------------
//
// The two stores to +0x0C at 0x0071B1F1 and 0x0071B1F7 are both the original's
// and the second undoes the first: the increment is written and then written
// over by the value read before it. That is what `x = x++` compiles to, and it
// is transcribed as it stands rather than tidied into an `if`, exactly as in
// 0x0071B740. The net effect is that +0x0C keeps its old value on the one path
// and takes nought on the other.
//
// -- the rounded product ----------------------------------------------------
//
// 0x0071B395 multiplies the near rate by an eighth and 0x0071B39B stores the
// product to a stack word, and that word is read back twice -- at 0x0071B3A5
// and again at 0x0071B46A. The same product is also taken at 0x0071B392's
// predecessor 0x0071B359 and compared WITHOUT being stored, so that one is the
// full-width one. Both are written out here as they stand: the first through
// `Wide`, the second through a `volatile float` slot, because at -O3 a
// `const float` holding a product of two floats is not rounded at all.
//
// -- what the calls are -----------------------------------------------------
//
// 0x00700DB0 is ours (math/fields.cpp), so it goes through `CodeAt`: a call by
// name would reach our copy even on an address the module has yielded to a
// neighbouring plugin. 0x00700E80 and 0x00715B90 are still the game's. The
// second answers a float in st(0) -- 0x0071B28E compares it without storing it
// first -- so it is taken as `long double`: naming it `float` would ask GCC to
// round the answer before the comparison the original makes on the raw one.
// The answer of 0x00700DB0 is thrown away at 0x0071B240, 0x0071B285 and
// 0x0071B2B8, as its two neighbours throw it away too.
//
// The exit at 0x0071B20F is a tail jump into 0x00700E80, which is a call and an
// immediate return: the target takes no stack arguments, so the stack it sees
// is the same either way.
//
// The participant at +0x130 is read twice and guarded only once. At 0x0071B1B4
// the original tests it and at 0x0071B36C it does not; both are written out as
// they stand.
//
// The shared record at 0x00993CC8 is what places this in nis/, together with
// the dispatch at 0x0071F4A0 that reaches all three of these bodies in a row.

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

// 0x0071B1A0.
void NFS_THISCALL WeighModeTimers_71b1a0(void* self) {
    void* const shared = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));

    // 0x0071B1AE. The participant is guarded here and its state asked for;
    // a missing participant leaves the flag clear, as the `xor bl,bl` at
    // 0x0071B1CE does.
    bool settled = false;
    {
        void* const participant = At<void*>(shared, 0x130);
        if (participant != nullptr) {
            settled =
                At<StateFn>(At<void*>(participant, 0x0), 0x114)(participant) == 2;
        }
    }

    // 0x0071B1D0. Below the angle, or while the flag is held, the counter is
    // read and put back one higher -- and then put back as it was.
    int held = 0;
    if (!settled) {
        if (At<float>(self, 0x24) < Constant(NFS_AT_INT(sharedFloatThirty)) ||
            At<unsigned char>(self, 0x40) != 0) {
            held = At<int>(self, 0xc);
            At<int>(self, 0xc) = held + 1;  // 0x0071B1F1, undone below
        }
    }
    At<int>(self, 0xc) = held;  // 0x0071B1F7

    // 0x0071B1F4. Past the far rate there is nothing to weigh.
    if (At<float>(self, 0x48) > Constant(NFS_AT_INT(rdata_008B0E74))) {
        ::nfs::Named<StepFn>(&::nfs::message::Start_700e80)(self);
        return;
    }

    // 0x0071B214. One while the second angle is still short of its bound.
    {
        const float sample =
            At<float>(self, 0x38) < Constant(NFS_AT_INT(rdata_008B0E68)) ? 1.0f : 0.0f;
        ::nfs::Named<AverageFn>(&::nfs::math::AverageAndClamp)(self, sample);
    }

    // 0x0071B242. Early in the run the share is carried towards one; after
    // that it is carried towards itself, which leaves it where it is.
    {
        const float sample = Since(At<int>(shared, 0x220)) < Constant(NFS_AT_INT(rdata_008B0E6C))
                                 ? 1.0f
                                 : At<float>(self, 0x28);
        ::nfs::Named<AverageFn>(&::nfs::math::AverageAndClamp)(self, sample);
    }

    // 0x0071B287. The same again, this time against the shared measure.
    {
        const float sample =
            ::nfs::CodeAt<MeasureFn>(0x00715b90u)(shared) <
                    Constant(NFS_AT_INT(rdata_008B0E6C))
                ? 1.0f
                : At<float>(self, 0x28);
        ::nfs::Named<AverageFn>(&::nfs::math::AverageAndClamp)(self, sample);
    }

    // 0x0071B2BA. While the flag is held the share is pinned between nought
    // and a half. The lower arm stores the constant itself, not the share.
    const bool holding = At<unsigned char>(self, 0x40) != 0;
    if (holding) {
        float share = At<float>(self, 0x28);
        if (!(share > Constant(NFS_AT_INT(sharedFloatZero)))) {
            share = Constant(NFS_AT_INT(sharedFloatZero));
        } else if (Constant(NFS_AT_INT(sharedFloatHalf)) < share) {
            share = Constant(NFS_AT_INT(sharedFloatHalf));
        }
        At<float>(self, 0x28) = share;
    }

    // 0x0071B2F9.
    if (At<int>(shared, 0x1d4) == 2) {
        PostMode(self, 0x3e7);
        return;
    }

    // 0x0071B31D. A held flag is let go once the angle is past its bound or
    // the shared state has moved on; while it is held and neither has
    // happened, there is nothing more to do.
    if (holding && !settled) {
        if (At<float>(self, 0x24) > Constant(NFS_AT_INT(sharedFloatThirty)) ||
            At<int>(shared, 0x138) == 2) {
            At<unsigned char>(self, 0x40) = 0;
            At<float>(self, 0x28) = 1.0f;
            At<int>(self, 0x18) = NFS_OBJ(publishedWorldClockTicks);
        } else {
            return;
        }
    }

    // 0x0071B356. The participant is read here without a guard, as it stands.
    if (Wide(At<float>(self, 0x44)) * Constant(NFS_AT_INT(earlySharedFloatOneEighth)) >
        At<float>(shared, 0x108)) {
        void* const participant = At<void*>(shared, 0x130);
        if (At<FlagFn>(At<void*>(participant, 0x0), 0x30)(participant)) {
            At<float>(self, 0x28) = 0.86f;  // 0x3F5C28F6, before the post
            PostMode(self, 1);
            return;
        }
    }

    // 0x0071B392. The same product again, this time rounded into a stack word
    // that two comparisons below read back.
    volatile float slot = Wide(At<float>(self, 0x44)) * Constant(NFS_AT_INT(earlySharedFloatOneEighth));
    const float bounded = slot;

    if (At<float>(shared, 0x108) < bounded && At<int>(shared, 0x1d4) == 1 &&
        Since(At<int>(shared, 0x218)) > Constant(NFS_AT_INT(earlySharedFloatFour)) &&
        Since(At<int>(shared, 0x220)) > Constant(NFS_AT_INT(earlySharedFloatFour))) {
        PostMode(self, 3);
        return;
    }

    // 0x0071B415.
    if (At<int>(self, 0xc) != 0) {
        return;
    }

    const int mode = At<int>(shared, 0x1d4);
    if (mode == 2) {
        return;
    }

    // 0x0071B42F. With the participant settled the choice is made on the rate
    // alone and nothing below is reached.
    if (settled) {
        if (Wide(At<float>(self, 0x44)) * Constant(NFS_AT_INT(sharedFloat0p35)) >
            At<float>(shared, 0x108)) {
            PostMode(self, 3);
        } else {
            PostMode(self, 2);
        }
        return;
    }

    // 0x0071B467.
    if (At<float>(self, 0x34) < bounded && mode == 1) {
        PostMode(self, 3);
        return;
    }

    // 0x0071B48A.
    if (Wide(At<float>(self, 0x44)) * Constant(NFS_AT_INT(sharedFloatHalf)) <
        At<float>(self, 0x34)) {
        PostMode(self, 2);
        return;
    }

    // 0x0071B4AD. The share is put down to a little over a third AFTER the
    // post, which is the order 0x0071B4C6 has.
    if (At<float>(self, 0x38) < Constant(NFS_AT_INT(rdata_008B0E68))) {
        PostMode(self, 1);
        At<float>(self, 0x28) = 0.35f;  // 0x3EB33333
    }
}

}  // namespace nfs::nis

NFS_BIND_CODE(0x0071b1a0, nfs::nis::WeighModeTimers_71b1a0);
NFS_DIAGNOSTIC_CODE(0x0071b1a0, nfs::nis::WeighModeTimers_71b1a0);
