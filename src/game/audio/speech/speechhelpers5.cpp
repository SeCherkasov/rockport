#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/speech/pursuit_speech_flow.h"
#include "game/audio/legacy/soundai.h"
#include "game/audio/speech/speech_code_groups.h"
#include "game/containers/partition_sort.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

namespace nfs::audio {
bool NFS_THISCALL IsCopSpeechBusy_4bac70(void* self);;
using IsCopSpeechBusy_4bac70Fn = bool NFS_THISCALL(void* self);;
}  // namespace nfs::audio

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
unsigned NFS_THISCALL Forward_717500(void* self);
}  // namespace nfs::audio
namespace nfs::math {
long double RandomScaled(float scale);
}  // namespace nfs::math
namespace nfs::shape32 {
void NFS_THISCALL ReleaseWordVector(void* self);
}  // namespace nfs::shape32
namespace nfs::sweep28 {
}  // namespace nfs::sweep28
namespace nfs::sweepK {
unsigned NFS_THISCALL EmitDispPursuitEscalation_7171e0(void* self);
}  // namespace nfs::sweepK



// Engage, Leave, Prompt, Surround, zSpeech.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace



}  // namespace nfs::audio


namespace nfs::audio {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
using PlainFn = void NFS_THISCALL(void* self);
using PushFn = void NFS_THISCALL(void* self, const void* value);

}  // namespace

// ---------------------------------------------------------------------------
// 0x0071A940, 620 bytes. thiscall, bare `ret`; 0x0071E8A0 calls it. Only
// in the sound AI's (0x00993CC8) state 2 at +0x138 and 0 at +0x1D4. The
// strategy at +0x130 reports a level (slot +0x60), kept as a float. With
// the level above zero (the full width, mask 0x41) and below one at
// 0x0089096C (mask 0x05, `jnp`), or the strategy's slot +0x30 answering, a
// random active cop (0x007153B0 with 1, 0) not busy (slot +0x1A0) runs slot
// +0xB4 unless speech 0x5A is allowed under group 4 (0x00709D00).
//
// With bit 2 of our +0x4C, the level below one and the seconds since our
// +0x3C not below +0x64 of the AI's +0x184, the pursuers whose slots +0x60,
// +0x70 and +0x19C answer are gathered into a local word vector and, with
// more than one, ordered (0x00711930). Under bit 3 the cop at our +0x60
// runs slot +0xB8 when its slot +0x1DC is not at most those seconds (mask
// 0x41, `jp`) and +0xB4 otherwise; bit 3 and bit 10 of the AI's +0x54 are
// dropped. Without that cop, the first gathered runs slot +0xBC with -1
// when the AI's +0x108 is not below +0x2C of its +0x184, else slot +0xB4
// unless busy. Bit 2 is dropped last.
void NFS_THISCALL Prompt_71a940(void* self) {
    using LevelFn = long double NFS_THISCALL(void* self);
    using FlagFn = unsigned char NFS_THISCALL(void* self);
    using ReserveFn = void NFS_THISCALL(void* self, unsigned count);
    using SayFn = void NFS_THISCALL(void* self, int code);
    using ReleaseFn = void NFS_THISCALL(void* self);
    void* const ai = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (At<int>(ai, 0x138) != 2 || At<int>(ai, 0x1d4) != 0) {
        return;
    }
    void* const strategy = At<void*>(ai, 0x130);
    const long double wide = Slot<LevelFn>(strategy, 0x60)(strategy);
    volatile float levelSlot = static_cast<float>(wide);
    const float level = levelSlot;
    const float one = NFS_OBJ(sharedUnitAndBaseInterface, .unity);
    bool act = wide > NFS_OBJ(sharedFloatZero) && level < one;
    if (!act) {
        void* const again = At<void*>(ai, 0x130);
        act = Slot<FlagFn>(again, 0x30)(again) != 0;
    }
    if (act) {
        void* const cop = ::nfs::audio::PursuitSpeechFlow::SelectActive(ai, 1, 0);
        if (cop != nullptr && Slot<FlagFn>(cop, 0x1a0)(cop) == 0 &&
            ::nfs::audio::SpeechCodeGroups::Contains(0x5a, 4) == 0) {
            Slot<PlainFn>(cop, 0xb4)(cop);
        }
    }
    if ((At<unsigned char>(self, 0x4c) & 4u) == 0u || !(level < one)) {
        return;
    }
    const long double seconds =
        static_cast<long double>(NFS_OBJ(publishedWorldClockTicks) -
                                 At<int>(self, 0x3c)) *
        NFS_OBJ(sharedQuarterMillisecond);
    volatile float secondsSlot = static_cast<float>(seconds);
    if (!(seconds >= At<float>(At<void*>(ai, 0x184), 0x64))) {
        return;
    }
    const float elapsed = secondsSlot;
    unsigned gathered[5] = {NFS_AT(rdata_008B264C, 0xc), 0u, 0u, 0u, 0u};
    void* const body = &gathered[1];
    ::nfs::CodeAt<ReserveFn>(0x00712180u)(
        body, static_cast<const SoundAI*>(ai)->PursuerCount());
    for (unsigned char* entry = At<unsigned char*>(ai, 0x5c);
         entry != At<unsigned char*>(ai, 0x60); entry += 8) {
        void* pursuer = At<void*>(entry, 0x4);
        if (Slot<FlagFn>(pursuer, 0x60)(pursuer) != 0 &&
            Slot<FlagFn>(pursuer, 0x70)(pursuer) != 0 &&
            Slot<FlagFn>(pursuer, 0x19c)(pursuer) != 0) {
            ::nfs::CodeAt<PushFn>(0x00713750u)(body, &pursuer);
        }
    }
    void** const first = reinterpret_cast<void**>(gathered[2]);
    void** const last = reinterpret_cast<void**>(gathered[3]);
    const unsigned count =
        first != nullptr ? static_cast<unsigned>(
                               static_cast<int>(gathered[3] - gathered[2]) >>
                               2)
                         : 0u;
    if (count != 0u) {
        if (count > 1u) {
            nfs::containers::PartitionSort::SortAllPursuitWords(first, last);
        }
        void* const lead = *first;
        bool own = true;
        if ((At<unsigned char>(self, 0x4c) & 8u) != 0u) {
            void* const chaser = At<void*>(self, 0x60);
            if (chaser != nullptr) {
                own = false;
                const long double reach =
                    Slot<LevelFn>(chaser, 0x1dc)(chaser);
                void* const again = At<void*>(self, 0x60);
                if (!(reach <= elapsed)) {
                    Slot<PlainFn>(again, 0xb8)(again);
                } else {
                    Slot<PlainFn>(again, 0xb4)(again);
                }
            }
            At<unsigned>(self, 0x4c) &= ~8u;
            At<unsigned>(ai, 0x54) &= ~0x400u;
        }
        if (own) {
            if (At<float>(ai, 0x108) >=
                At<float>(At<void*>(ai, 0x184), 0x2c)) {
                Slot<SayFn>(lead, 0xbc)(lead, -1);
            } else if (Slot<FlagFn>(lead, 0x1a0)(lead) == 0) {
                Slot<PlainFn>(lead, 0xb4)(lead);
            }
        }
        At<unsigned>(self, 0x4c) &= ~4u;
    }
    ::nfs::Named<ReleaseFn>(&::nfs::shape32::ReleaseWordVector)(gathered);
}

}  // namespace nfs::audio

namespace nfs::audio {
// ---------------------------------------------------------------------------
// 0x0071AE40, 424 bytes. thiscall, bare `ret`; 0x0071E8A0 calls it. With
// the sound AI (0x00993CC8) counting pursuers at +0x148 and the seconds
// since its +0x21C not below 0x00890D3C (mask 0x05, `jnp`), the pursuers
// whose slots +0x60 and +0x70 answer are gathered into a local word
// vector. When every one of them has slot +0x1E0 above 0x00890DBC (a byte
// count against the vector's) and bit 5 of the AI's +0x54 is clear, a
// random active cop (0x007153B0 with 0, 0) runs slot +0xC8. The storage
// goes back to the pool at 0x00925B30 by hand.
void NFS_THISCALL Surround_71ae40(void* self) {
    (void)self;
    using FlagFn = unsigned char NFS_THISCALL(void* self);
    using RangeFn = long double NFS_THISCALL(void* self);
    using ReserveFn = void NFS_THISCALL(void* self, unsigned count);
    void* const ai = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (At<short>(ai, 0x148) < 1) {
        return;
    }
    const long double seconds =
        static_cast<long double>(NFS_OBJ(publishedWorldClockTicks) -
                                 At<int>(ai, 0x21c)) *
        NFS_OBJ(sharedQuarterMillisecond);
    if (seconds < NFS_OBJ(earlySharedFloatTwo)) {
        return;
    }
    unsigned gathered[5] = {NFS_AT(rdata_008B264C, 0xc), 0u, 0u, 0u, 0u};
    void* const body = &gathered[1];
    ::nfs::CodeAt<ReserveFn>(0x00712180u)(body, static_cast<const SoundAI*>(ai)->PursuerCount());
    for (unsigned char* entry = At<unsigned char*>(ai, 0x5c);
         entry != At<unsigned char*>(ai, 0x60); entry += 8) {
        void* pursuer = At<void*>(entry, 0x4);
        if (Slot<FlagFn>(pursuer, 0x60)(pursuer) != 0 &&
            Slot<FlagFn>(pursuer, 0x70)(pursuer) != 0) {
            ::nfs::CodeAt<PushFn>(0x00713750u)(body, &pursuer);
        }
    }
    void** const first = reinterpret_cast<void**>(gathered[2]);
    if (first == nullptr) {
        return;
    }
    const unsigned count = static_cast<unsigned>(
        static_cast<int>(gathered[3] - gathered[2]) >> 2);
    if (count != 0u) {
        unsigned char near = 0;
        for (void** at = first; at != reinterpret_cast<void**>(gathered[3]);
             ++at) {
            if (Slot<RangeFn>(*at, 0x1e0)(*at) >
                NFS_OBJ(earlySharedFloatEight)) {
                ++near;
            }
        }
        if (near == count && ((At<unsigned>(ai, 0x54) >> 5) & 1u) == 0u) {
            void* const cop =
                ::nfs::audio::PursuitSpeechFlow::SelectActive(ai, 0, 0);
            if (cop != nullptr) {
                Slot<PlainFn>(cop, 0xc8)(cop);
            }
        }
    }
    const unsigned bytes = static_cast<unsigned>(
        (static_cast<int>(gathered[4] - gathered[2]) >> 2) << 2);
    ::nfs::memory::FastMemFree(::nfs::memory::kFastMem,
                                       first, bytes, nullptr);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0071a940, nfs::audio::Prompt_71a940);
NFS_DIAGNOSTIC_CODE(0x0071a940, nfs::audio::Prompt_71a940);
NFS_BIND_CODE(0x0071ae40, nfs::audio::Surround_71ae40);
NFS_DIAGNOSTIC_CODE(0x0071ae40, nfs::audio::Surround_71ae40);
