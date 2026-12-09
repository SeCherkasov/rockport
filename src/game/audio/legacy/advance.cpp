#include "core/original_data/shared/shared_float_operands.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/legacy/soundai.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
bool NFS_THISCALL IsCopSpeechBusy_4bac70(void* self);;
using IsCopSpeechBusy_4bac70Fn = bool NFS_THISCALL(void* self);;
}  // namespace nfs::audio

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
long double RandomScaled(float scale);
}  // namespace nfs::math
namespace nfs::shape32 {
void NFS_THISCALL ReleaseWordVector(void* self);
}  // namespace nfs::shape32
namespace nfs::sweep28 {
}  // namespace nfs::sweep28



// Advance, Outrun, zSpeech.obj.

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

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

using KindFn = int NFS_THISCALL(void* self);
using PlainFn = void NFS_THISCALL(void* self);
using PushFn = void NFS_THISCALL(void* self, const void* value);

using NextFn = void NFS_THISCALL(void* self, int state);

// The part of 0x00714AA0 that runs over the gathered pursuers; every exit
// comes back to the vector's release.
void Decide(void* self, void* ai, void* strategy, const unsigned* gathered) {
    using KindFn = int NFS_THISCALL(void* self);
    using FlagFn = bool NFS_THISCALL (void* self);
    using SayFn = void NFS_THISCALL(void* self, int code);
    using DrawFn = long double(float scale);
    if (gathered[2] == 0u) {
        Slot<NextFn>(self, 0xc)(self, 999);
        return;
    }
    const unsigned count = static_cast<unsigned>(
        static_cast<int>(gathered[3] - gathered[2]) >> 2);
    if (count == 0u) {
        Slot<NextFn>(self, 0xc)(self, 999);
        return;
    }
    if (count == 1u) {
        At<unsigned>(self, 0x10) |= 1u;
    }
    void* const current = At<void*>(ai, 0x130);
    if (At<int>(self, 0x2c) != Slot<KindFn>(current, 0x68)(current) &&
        Slot<KindFn>(At<void*>(ai, 0x130), 0x68)(At<void*>(ai, 0x130)) !=
            4 &&
        Slot<KindFn>(At<void*>(ai, 0x130), 0x68)(At<void*>(ai, 0x130)) !=
            7 &&
        count > 1u) {
        void* const cop = At<void*>(ai, 0xdc);
        Slot<SayFn>(cop, 0xc0)(cop, 1);
        Slot<NextFn>(self, 0xc)(self, 1);
        return;
    }
    if (Slot<FlagFn>(strategy, 0x30)(strategy) != 0 ||
        Slot<FlagFn>(strategy, 0x58)(strategy) != 0) {
        const float scale = 1.0f;
        switch (Slot<KindFn>(strategy, 0x68)(strategy)) {
        case 1:
            if (count <= 1u) {
                return;
            }
            if (::nfs::Named<DrawFn>(&::nfs::math::RandomScaled)(scale) >
                NFS_OBJ(sharedFloatHalf)) {
                void* const cop =
                    ::nfs::audio::SoundAI::FindClosestCop(ai, 0, 0);
                if (cop != nullptr) {
                    Slot<PlainFn>(cop, 0xf8)(cop);
                }
            } else {
                void* const cop = At<void*>(ai, 0xdc);
                Slot<PlainFn>(cop, 0xac)(cop);
            }
            Slot<NextFn>(self, 0xc)(self, 1000);
            return;
        case 2:
        case 3:
            if (count <= 1u) {
                return;
            }
            if (::nfs::Named<DrawFn>(&::nfs::math::RandomScaled)(scale) >
                NFS_OBJ(sharedFloatHalf)) {
                void* const cop = At<void*>(ai, 0xdc);
                Slot<PlainFn>(cop, 0xac)(cop);
            } else {
                Slot<PlainFn>(self, 0x44)(self);
            }
            Slot<NextFn>(self, 0xc)(self, 1000);
            return;
        case 5: {
            void* const other = At<void*>(ai, 0xe0);
            if (other != nullptr) {
                Slot<SayFn>(other, 0x90)(other, 1);
            }
            return;
        }
        default: {
            void* const cop =
                ::nfs::audio::SoundAI::FindClosestCop(ai, 0, 0);
            if (cop != nullptr) {
                Slot<PlainFn>(cop, 0x12c)(cop);
            }
            return;
        }
        }
    }
    const auto* sound = static_cast<const SoundAI*>(ai);
    if (At<int>(ai, 0x1d4) == 0) {
        if ((Slot<KindFn>(strategy, 0x68)(strategy) == 1 ||
             Slot<KindFn>(strategy, 0x68)(strategy) == 2 ||
             Slot<KindFn>(strategy, 0x68)(strategy) == 3 ||
             Slot<KindFn>(strategy, 0x68)(strategy) == 6) &&
            static_cast<unsigned>(sound->VoiceWordCount()) < 1u &&
            count > 1u) {
            Slot<NextFn>(self, 0xc)(self, 5);
            return;
        }
        for (unsigned char* entry = At<unsigned char*>(ai, 0x5c);
             entry != At<unsigned char*>(ai, 0x60); entry += 8) {
            void* const pursuer = At<void*>(entry, 0x4);
            if (Slot<FlagFn>(pursuer, 0x1ac)(pursuer) != 0) {
                void* const again = At<void*>(entry, 0x4);
                Slot<PlainFn>(again, 0x12c)(again);
            }
        }
        if (At<float>(ai, 0x13c) >
            At<float>(At<void*>(ai, 0x184), 0xa8)) {
            Slot<NextFn>(self, 0xc)(self, 2);
            return;
        }
    }
    using LevelFn = long double NFS_THISCALL(void* self);
    const unsigned held = static_cast<unsigned>(sound->VoiceWordCount());
    if (held >= At<unsigned>(self, 0x28) &&
        !(Slot<LevelFn>(strategy, 0x1c)(strategy) >
          NFS_OBJ(sharedFloatQuarter)) &&
        count != 1u) {
        At<int>(self, 0x28) = sound->VoiceWordCount();
        return;
    }
    At<unsigned>(self, 0x28) = static_cast<unsigned>(sound->VoiceWordCount());
    At<int>(self, 0x30) = 0x20;
    Slot<NextFn>(self, 0xc)(self, 4);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00714AA0, 1060 bytes. thiscall, bare `ret`; our slot +0x0C takes the
// next state. With the sound AI (0x00993CC8) in state 2 at +0x1D4 it is
// 999. Nothing more happens without a cop at +0xDC, while the speech
// manager (0x00992230) has bit 3 of +0x28 set or its channel at +0x2C is
// quiet (0x004BAC70), and state 1 goes to 2.
//
// The pursuers at +0x5C whose slot +0x60 answers are gathered into a local
// word vector; none gives 999, exactly one sets bit 0 of our +0x10. Past
// that the strategy at +0x130 (slot +0x68 its kind), unless its kind is our
// +0x2C, 4 or 7 or there is only one pursuer, has the cop's slot +0xC0 take
// 1 and gives state 1.
//
// When the strategy's slot +0x30 or +0x58 answers, its kind picks: 1 and
// 2 or 3 need two pursuers and a draw (0x0045DA70) above 0x008B0E70; 1
// then has the nearest cop (0x00708390 with 0, 0) run slot +0xF8, else the
// held cop runs +0xAC; 2 and 3 run the held cop's +0xAC, else our +0x44;
// all give 1000. Kind 5 hands 1 to slot +0x90 of +0xE0, anything else has
// the nearest cop run slot +0x12C.
//
// Otherwise, in the AI's state 0 with a kind of 1, 2, 3 or 6, an empty
// list at +0xE8 (0x00702300) and two pursuers give 5; failing that every
// pursuer whose slot +0x1AC answers runs +0x12C, and the AI's +0x13C above
// +0xA8 of its +0x184 gives 2. Last, with the list at +0xE8 holding at
// least our +0x28 words, the strategy's slot +0x1C not above 0x008910F0
// and more than one pursuer, +0x28 takes the list's count; else +0x28 takes
// it, +0x30 takes 0x20 and the state is 4.
void NFS_THISCALL Advance_714aa0(void* self) {
    using FlagFn = unsigned char NFS_THISCALL(void* self);
    void* const ai = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    void* const strategy = At<void*>(ai, 0x130);
    if (At<int>(ai, 0x1d4) == 2) {
        Slot<NextFn>(self, 0xc)(self, 999);
        return;
    }
    if (At<void*>(ai, 0xdc) == nullptr) {
        return;
    }
    void* const speech = NFS_OBJ(bss_00992230);
    if (speech != nullptr) {
        if (((At<unsigned>(speech, 0x28) >> 3) & 1u) != 0u) {
            return;
        }
        if (::nfs::Named<::nfs::audio::IsCopSpeechBusy_4bac70Fn>(&::nfs::audio::IsCopSpeechBusy_4bac70)(
                static_cast<unsigned char*>(At<void*>(speech, 0x2c)) + 4) ==
            0) {
            return;
        }
    }
    if (At<int>(ai, 0x1d4) == 1) {
        Slot<NextFn>(self, 0xc)(self, 2);
        return;
    }
    // +0x00 the vtable, +0x08 first, +0x0C last, +0x10 end; the helpers
    // take the body at +0x04, which the original leaves unwritten.
    unsigned gathered[5] = {NFS_AT(rdata_008B264C, 0xc), 0u, 0u, 0u, 0u};
    void* const body = &gathered[1];
    const unsigned first = At<unsigned>(ai, 0x5c);
    unsigned reserve = 0u;
    if (first != 0u) {
        reserve = static_cast<unsigned>(
            static_cast<int>(At<unsigned>(ai, 0x60) - first) >> 3);
    }
    using ReserveFn = void NFS_THISCALL(void* self, unsigned count);
    ::nfs::CodeAt<ReserveFn>(0x00712180u)(body, reserve);
    for (unsigned char* entry = At<unsigned char*>(ai, 0x5c);
         entry != At<unsigned char*>(ai, 0x60); entry += 8) {
        void* pursuer = At<void*>(entry, 0x4);
        if (Slot<FlagFn>(pursuer, 0x60)(pursuer) != 0) {
            ::nfs::CodeAt<PushFn>(0x00713750u)(body, &pursuer);
        }
    }
    Decide(self, ai, strategy, gathered);
    using ReleaseFn = void NFS_THISCALL(void* self);
    ::nfs::Named<ReleaseFn>(&::nfs::shape32::ReleaseWordVector)(gathered);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00714aa0, nfs::audio::Advance_714aa0);
NFS_DIAGNOSTIC_CODE(0x00714aa0, nfs::audio::Advance_714aa0);
