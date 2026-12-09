#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/curves/gain_curve.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/mixer/nfsmixmap.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <bit>
#include <cstdint>

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void NFS_THISCALL PackVoiceParameters_4e9b30(void* self);
void NFS_THISCALL StepVoiceCurvePairs_4f18e0(void* self);
void NFS_THISCALL StepVoiceEnvelopes_4f17f0(void* self);
}  // namespace nfs::audio



// 0x004F4270, 343 bytes, thiscall -- `this` in ecx at 0x004F4277
// (`mov edi,ecx`) and `ret 0x8` at 0x004F43C4, so two stack words. The first
// is a float: it is loaded with `fld [esp+0x4]` at 0x004F4270, before the
// three pushes, and again from the same slot at 0x004F42B2. The second is a
// plain word (0x004F4292). Both slots are reused as locals once their values
// are spent -- the loop counter at 0x004F42FF and the inner count at
// 0x004F4358 -- which is why nothing further reads them.
//
// The head publishes the frame's state onto the object:
//
//   self+0x1DC takes the previous self+0x1D8 (0x004F4279) before self+0x1D8
//   takes the new one, so the pair is "last" and "current". The word is moved
//   with `mov` and written with `fstp`, which is one field under two types and
//   is why the store goes through StoreWord.
//
//   self+0x40 takes the previous self+0x44 (0x004F428F, 0x004F42A6) before
//   self+0x44 takes the second argument -- again "last" and "current".
//
//   self+0x48 takes the first argument's word (0x004F428B), self+0x1D8 that
//   argument divided by 0x008F03DC and self+0x4C that argument times 1000.0
//   (0x00894200). Both of those end in `fstp`, so both are rounded to float
//   where they land.
//
// Then two walks.
//
// The first (0x004F42C1) runs self+0x7C times over the records at self+0x130,
// sixteen bytes each, and refills two words of every one: +0x0C from
// 0x004E42A0 asked for the shape in the low nibble of the record's fourth
// byte and the word behind the record's +0x04, and +0x08 from 0x004E4180 fed
// that answer.
//
// The second (0x004F4310) runs self+0x17C times over the pairs at self+0x13C,
// eight bytes each. For each pair it takes 0x7FFF minus the +0x0C of the word
// behind the second half, scales that by the first half's +0x0C, and asks
// 0x004E4180 about 0x7FFF minus the result; the first half's +0x08 is added
// on. The scale that multiplies it starts at 0x7FFF and is walked down
// through the pointers at (second+0x04), as many as the unsigned byte at
// (*first)+0x07 says -- and stays 0x7FFF when that list is null or the count
// is zero (0x004F434C, 0x004F4356). The product lands in second+0x08.
//
// The tail is five calls on the object itself (0x004F439E..0x004F43BA), the
// last of them the body in voiceparams.cpp.

namespace nfs::audio {
namespace {

// Stock 0x004F4285 reads this exact binary32 divisor before the float store.
constexpr float kMixMapFrameDuration = std::bit_cast<float>(0x3d08ab85u);

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x004E42A0 and 0x004E4180, both cdecl and both ours already.

// The four bodies the tail runs on `this`: thiscall, bare `ret`, nothing on
// the stack. 0x004F18E0 and 0x004F17F0 are still the game's; 0x004E30D0,
// 0x004E3160 and 0x004E9B30 are ours.
using StepFn = void NFS_THISCALL(void* self);

}  // namespace

void NFS_THISCALL NFSMixMap_ProcessMixMap(void* self, float elapsed,
                                        unsigned stamp) {
    auto* const nfs_mix_map = static_cast<NFSMixMap*>(self);
    ::nfs::StoreWord(self, 0x1dc, nfs_mix_map->field_1d8);
    ::nfs::StoreWord(self, 0x48, elapsed);
    nfs_mix_map->field_40 = nfs_mix_map->field_44;
    nfs_mix_map->field_44 = stamp;

    ::nfs::StoreWord(
        self, 0x1d8,
        static_cast<float>(static_cast<long double>(elapsed) /
                           kMixMapFrameDuration));
    ::nfs::StoreWord(
        self, 0x4c,
        static_cast<float>(static_cast<long double>(elapsed) *
                           Global<const float>(NFS_AT(sharedMillisecondsPerSecond))));

    {
        unsigned char* record =
            static_cast<unsigned char*>(At<void*>(self, 0x130));
        int index = 0;
        while (index < nfs_mix_map->field_7c) {
            const int sampled = SampleGainCurve(
                At<unsigned char>(record, 0x3) & 0xfu,
                At<int>(At<void*>(record, 0x4), 0x0), 0);
            At<int>(record, 0xc) = sampled;
            At<int>(record, 0x8) = LookupPatternDecibels(static_cast<unsigned>(sampled));
            record += 0x10;
            ++index;
        }
    }

    {
        unsigned char* pair = static_cast<unsigned char*>(nfs_mix_map->field_13c);
        int index = 0;
        while (index < nfs_mix_map->field_17c) {
            void* const source = At<void*>(pair, 0x0);
            void* const sink = At<void*>(pair, 0x4);

            // Stock 0x004F4321–0x004F4381 keeps the low DWORD of each
            // product before shifting it as a signed value.
            const auto multiplyQ15 = [](std::uint32_t lhs, std::uint32_t rhs) {
                return std::bit_cast<std::int32_t>(lhs * rhs) >> 15;
            };
            const auto fall = 0x7fffu -
                              static_cast<std::uint32_t>(At<int>(At<void*>(sink, 0x0), 0xc));
            const auto level = 0x7fffu -
                               static_cast<std::uint32_t>(multiplyQ15(fall, At<int>(source, 0xc)));
            const auto value = static_cast<std::uint32_t>(LookupPatternDecibels(level)) +
                               static_cast<std::uint32_t>(At<int>(source, 0x8));

            int scale = 0x7fff;
            int** stage = static_cast<int**>(At<void*>(sink, 0x4));
            if (stage != nullptr) {
                int left = At<unsigned char>(At<void*>(source, 0x0), 0x7);
                while (left > 0) {
                    scale = multiplyQ15(**stage, scale);
                    ++stage;
                    --left;
                }
            }

            At<int>(sink, 0x8) = multiplyQ15(scale, value);
            pair += 8;
            ++index;
        }
    }

    ::nfs::Named<StepFn>(&::nfs::audio::StepVoiceCurvePairs_4f18e0)(self);
    ::nfs::Named<StepFn>(&::nfs::audio::StepVoiceEnvelopes_4f17f0)(self);
    NFSMixMap::AccumulateBoundedInputs(static_cast<NFSMixMap*>(self));
    NFSMixMap::AccumulateEnabledInputs(static_cast<NFSMixMap*>(self));
    ::nfs::Named<StepFn>(&::nfs::audio::PackVoiceParameters_4e9b30)(self);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004f4270, nfs::audio::NFSMixMap_ProcessMixMap);
NFS_DIAGNOSTIC_CODE(0x004f4270, nfs::audio::NFSMixMap_ProcessMixMap);
