#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/speech_code_groups.h"
// SoundAI::DealWithDeadAir, 0x0071C930 of zSpeech.obj. Its only caller is
// 0x00721560 (SoundAI::OnTask).
//
// The name is the reference map's; ours said nothing about the body
// (sub_0071C930), and the form agrees with it -- every path ends in one of
// three speech slots of the unit, and which one depends on how long the air
// has been quiet.
//
// Convention: `this` in ecx (`mov esi,ecx` at 0x0071C932), bare `ret` at
// 0x0071CB0D, nothing answered. The `push ecx` at 0x0071C930 reserves the
// one slot the body has, and the only thing it holds is the integer the
// coprocessor loads at 0x0071C9A4; the `add esp,0x4` at 0x0071CB01 gives it
// back ahead of the tail jump.
//
// Three refusals open it: a non-null +0x1D4, a null unit at +0xDC, and a
// +0x138 of exactly one.
//
// Then the quiet is measured. +0x218 is when the unit last spoke and
// 0x00925AE8 is now, so the difference in units of 1/4000 (0x00890984) is
// the wait in seconds, and it is put against +0xAC of the profile at +0x184.
// Nothing narrows it on the way -- `fild`, `fmul`, `fcomp` with no store in
// between -- so it is a long double here.
//
//   * waited long enough (`test ah,0x1` with `jne`, which is the plain
//     `>=`): the target at +0xE0 speaks, and which slot it speaks with is
//     decided by its own slot 0x70, by the range check at 0x00701170, by a
//     non-negative +0x1F4 and by a coin that has to come up at or under
//     0.5. A null +0xE0 hands the line back to the unit at +0xDC instead,
//     and that is the one place the two objects are not the same one.
//
//   * not yet: the unit speaks, but only when neither 0x64 nor 0x9E is
//     already in flight and more than sixty seconds (0x00894ED8) stand at
//     +0x140. The same coin and the same two questions pick the slot.
//
// The tail is a question of its own rather than an `else`: with 0x9E in
// flight and 0x63 on the global list, the unit gets slot 0xE4 once more.
//
// The float comparisons are transcribed by their masks. `test ah,0x41` with
// `jne` leaves only "greater" falling through, so it is a plain `>` and an
// unordered pair refuses along with less and equal, exactly as C++ does.
// `test ah,0x1` with `jne` takes "less" and "unordered" away together, so
// the fall-through is a plain `>=`.

#include "core/hook.h"
#include "core/original.h"
#include "game/audio/legacy/soundai.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
long double RandomScaled(float scale);
}  // namespace nfs::math
namespace nfs::sweep03 {
bool CdeclFindByField8(unsigned key);
bool NFS_THISCALL RangeCheck1A4_1A8(void* self);
}  // namespace nfs::sweep03
namespace nfs::sweepK {
unsigned NFS_THISCALL EmitDispPursuitUpdate_717140(void* self, void* unit);
}  // namespace nfs::sweepK



namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

void* const* VtableOf(void* object) {
    return *reinterpret_cast<void* const* const*>(object);
}

// Slots 0x70, 0x8C, 0xD4 and 0xE4 of the unit's table: thiscall, no stack
// argument. The first answers a byte, the other three answer nothing.
using AskFn = unsigned char NFS_THISCALL(void* self);
using SpeakFn = void NFS_THISCALL(void* self);

inline unsigned char Ask(void* unit, unsigned slot) {
    return reinterpret_cast<AskFn*>(VtableOf(unit)[slot / 4])(unit);
}

inline void Speak(void* unit, unsigned slot) {
    reinterpret_cast<SpeakFn*>(VtableOf(unit)[slot / 4])(unit);
}

// 0x00709D00, ours (speech/speech_code_groups.cpp, SpeechCodeGroups::Contains). Cdecl, two stack
// arguments, bare `ret`; the key is one word and leaves17.cpp spells it as a
// pointer because that is what the records hold at +8.
// 0x00709C80, ours (CdeclFindByField8). Cdecl, one
// stack argument, bare `ret`.
using FindFn = bool(unsigned key);
// 0x00717140, ours (audio/emitdisppursuitupdate.cpp,
// EmitDispPursuitUpdate_717140). Thiscall, one stack argument, `ret 0x4`; the
// answer is dropped.
using EmitFn = unsigned NFS_THISCALL(void* self, void* unit);
// 0x00701170, ours (RangeCheck1A4_1A8). Thiscall, no
// stack argument, bare `ret`.
using RangeFn = bool NFS_THISCALL(void* self);
// 0x0045DA70, ours (math/random.cpp, RandomScaled). Cdecl, one stack
// argument, bare `ret`; the answer stays in st(0) at its full width, which
// is where the original's `fcomp` reads it, so it is a long double here.
using RandomFn = long double(float scale);

constexpr auto kNow = NFS_DATA_LOCATION(publishedWorldClockTicks);        // the shared word of now
constexpr auto kMinute = NFS_DATA_LOCATION(sharedFloat60);     // 60.0
constexpr auto kPerFourThousand = NFS_DATA_LOCATION(sharedQuarterMillisecond);  // 0.00025
constexpr auto kHalf = NFS_DATA_LOCATION(sharedFloatHalf);       // 0.5

inline unsigned char Contains(unsigned key, int group) {
    return ::nfs::audio::SpeechCodeGroups::Contains(key, group);
}

// The coin the two picks share: the slot is 0x8C when it comes up at or
// under half, 0xE4 otherwise. The refusals ahead of it -- a range check that
// says no and a negative +0x1F4 -- take the 0xE4 side as well.
inline bool WantsShortLine(void* self) {
    if (!::nfs::Named<RangeFn>(&::nfs::sweep03::RangeCheck1A4_1A8)(self)) {
        return false;
    }
    if (At<int>(self, 0x1f4u) < 0) {
        return false;
    }
    return !(::nfs::Named<RandomFn>(&::nfs::math::RandomScaled)(1.0f) >
             Global<float>(NFS_LOCATION_ADDRESS(kHalf)));
}

}  // namespace

void NFS_THISCALL DealWithDeadAir_71c930(void* self) {
    auto* const soundAI = static_cast<::nfs::audio::SoundAI*>(self);
    if (At<void*>(self, 0x1d4u) != nullptr) {
        return;
    }
    void* const unit = soundAI->field_dc;
    if (unit == nullptr) {
        return;
    }
    if (soundAI->field_138 == 1) {
        return;
    }

    // 0x0071C95E..0x0071C988.
    if (Contains(0x63u, 4) == 0 &&
        soundAI->field_140 > Global<float>(NFS_LOCATION_ADDRESS(kMinute))) {
        ::nfs::Named<EmitFn>(&::nfs::sweepK::EmitDispPursuitUpdate_717140)(soundAI->field_d8, unit);
    }

    // 0x0071C98D..0x0071C9B9.
    const int elapsed = static_cast<int>(Global<unsigned>(NFS_LOCATION_ADDRESS(kNow)) -
                                         soundAI->field_218);
    const long double waited = static_cast<long double>(elapsed) *
                               Global<float>(NFS_LOCATION_ADDRESS(kPerFourThousand));
    if (waited >= At<float>(soundAI->field_184, 0xacu)) {
        // 0x0071C9BF..0x0071CA4E. The original re-reads +0xE0 before every
        // one of these calls, and reaches for +0xDC only when it is null.
        if (soundAI->field_e0 == nullptr) {
            Speak(soundAI->field_dc, 0xd4u);
        } else if (Ask(soundAI->field_e0, 0x70u) == 0) {
            Speak(soundAI->field_e0, 0xd4u);
        } else if (WantsShortLine(self)) {
            Speak(soundAI->field_e0, 0x8cu);
        } else {
            Speak(soundAI->field_e0, 0xe4u);
        }
    } else if (Contains(0x64u, 4) == 0 && Contains(0x9eu, 4) == 0 &&
               soundAI->field_140 > Global<float>(NFS_LOCATION_ADDRESS(kMinute))) {
        // 0x0071CA89..0x0071CAD0.
        if (WantsShortLine(self)) {
            Speak(soundAI->field_dc, 0x8cu);
        } else {
            Speak(soundAI->field_dc, 0xe4u);
        }
    }

    // 0x0071CAD6..0x0071CB04, a question of its own rather than an else.
    if (Contains(0x9eu, 4) != 0 &&
        ::nfs::Named<FindFn>(&::nfs::sweep03::CdeclFindByField8)(0x63u)) {
        Speak(soundAI->field_dc, 0xe4u);
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0071c930, nfs::audio::DealWithDeadAir_71c930);
NFS_DIAGNOSTIC_CODE(0x0071c930, nfs::audio::DealWithDeadAir_71c930);
