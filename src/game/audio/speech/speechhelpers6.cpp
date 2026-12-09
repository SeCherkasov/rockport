#include "core/original_data/shared/shared_float_operands.h"
#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/speech/speech_event_list.h"
#include "game/audio/speech/pursuit_speech_catalog.h"
#include "game/sim/interface_index_storage.h"
#include "game/audio/speech/scheduled_speech_event.h"
#include "game/audio/speech/pursuit_speech_flow.h"
#include "game/audio/speech/speech_eventhistory.h"
#include "game/audio/speech/speech_code_groups.h"
#include "game/memory/byte_memory.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/audio/legacy/class_008b1f28.h"
#include "game/audio/legacy/soundai.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void NFS_THISCALL Engage_715250(void* self);
void NFS_THISCALL PickTalkingCop_71a770(void* self);
void NFS_THISCALL Prompt_71a940(void* self);
void NFS_THISCALL Remove_7159d0(void* self, unsigned key);
void NFS_THISCALL Spot_71abb0(void* self);
void NFS_THISCALL Surround_71ae40(void* self);
void NFS_THISCALL TrackHeadingReversal_70a840(void* self);
void NFS_THISCALL Track_70ab30(void* self);
void NFS_THISCALL Watch_70a760(void* self);
void* NFS_THISCALL GetRoadblock_704e00(void* self);
}  // namespace nfs::audio
namespace nfs::math {
long double RandomScaled(float scale);
}  // namespace nfs::math
namespace nfs::stl {
void NFS_THISCALL ListClear_7053d0(void* self);
}  // namespace nfs::stl
namespace nfs::sweep28 {
void NFS_THISCALL NotifyNearby_707f90(void* self);
void PickCount_71dac0(int level);
void* NFS_THISCALL FindAccepted_708270(void* self);
}  // namespace nfs::sweep28
namespace nfs::sweepK {
}  // namespace nfs::sweepK



// Answer, Refresh, Reply, Reset and others, zSpeech.obj.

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
using PlainFn = void NFS_THISCALL(void* self);

}  // namespace

// ---------------------------------------------------------------------------
// 0x0071AFF0, 382 bytes. thiscall, bare `ret`; 0x0071ED00 and 0x0071F410
// call it. Nothing happens without the sound AI (0x00993CC8). Speech 0x4C
// is the cop's call (0x00717740 on the AI's +0xD8 with the cop at +0xDC).
//
// With bit 1 of the AI's +0x54 clear and neither 0x200 nor 0x400 in our
// +0x24, and 0x4C neither pending (0x004CB460 on 0x00992718), allowed under
// group 4 (0x00709D00) nor playing (0x006FF320), the cop runs slot +0x158,
// is called with 0 and 0, and its slot +0x160 ends the body.
//
// Otherwise the call goes out with 1 and 0 when bit 1 is set and our 0x400
// is clear, or when bit 4 is set and our +0x24 holds 0x400 but no 0x3000;
// the cop runs slot +0x158, or +0x15C while 0x4C is pending, and our +0x24
// gains 0x400 and, under bit 4, 0x1000. Past that, with bits 1 and 2 set
// and our +0x24 holding 0x400, 0x200 and one of 0x6000 but not 0x800, the
// cop's slot +0x98 takes 8, the call goes out with 0 and 4, and +0x24
// gains 0x800.
void NFS_THISCALL Answer_71aff0(void* self) {
    void* const ai = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (ai == nullptr) {
        return;
    }
    using PlayingFn = unsigned char(int code);
    using CallFn = void NFS_THISCALL(void* self, void* cop, int loud,
                                     int mode);
    void* const pending = &::nfs::audio::SharedSpeechHistory();
    const bool first = (At<unsigned char>(ai, 0x54) & 1u) != 0u;
    if (!first && (At<unsigned>(self, 0x24) & 0x600u) == 0u) {
        if (static_cast<Speech_EventHistory*>(pending)->UseCount(0x4c) != 0 ||
            ::nfs::audio::SpeechCodeGroups::Contains(0x4c, 4) != 0 ||
            ::nfs::CodeAt<PlayingFn>(0x006ff320u)(0x4c) != 0) {
            return;
        }
        void* const cop = At<void*>(ai, 0xdc);
        if (cop == nullptr) {
            return;
        }
        Slot<PlainFn>(cop, 0x158)(cop);
        ::nfs::CodeAt<CallFn>(0x00717740u)(At<void*>(ai, 0xd8),
                                           At<void*>(ai, 0xdc), 0, 0);
        void* const held = At<void*>(ai, 0xdc);
        Slot<PlainFn>(held, 0x160)(held);
        return;
    }
    bool act;
    if (first && (At<unsigned>(self, 0x24) & 0x400u) == 0u) {
        act = true;
    } else {
        const unsigned flags = At<unsigned>(self, 0x24);
        act = ((At<unsigned>(ai, 0x54) >> 2) & 1u) != 0u &&
              (flags & 0x3000u) == 0u && (flags & 0x400u) != 0u;
    }
    if (act && At<void*>(ai, 0xdc) != nullptr) {
        const int queued =
            static_cast<Speech_EventHistory*>(pending)->UseCount(0x4c);
        void* const cop = At<void*>(ai, 0xdc);
        if (queued == 0) {
            Slot<PlainFn>(cop, 0x158)(cop);
        } else {
            Slot<PlainFn>(cop, 0x15c)(cop);
        }
        ::nfs::CodeAt<CallFn>(0x00717740u)(At<void*>(ai, 0xd8),
                                           At<void*>(ai, 0xdc), 1, 0);
        const unsigned raised = At<unsigned>(self, 0x24) | 0x400u;
        At<unsigned>(self, 0x24) = raised;
        if (((At<unsigned>(ai, 0x54) >> 2) & 1u) != 0u) {
            At<unsigned>(self, 0x24) = raised | 0x1000u;
        }
    }
    if ((At<unsigned char>(ai, 0x54) & 1u) == 0u) {
        return;
    }
    const unsigned flags = At<unsigned>(self, 0x24);
    if ((flags & 0x400u) == 0u || ((At<unsigned>(ai, 0x54) >> 1) & 1u) == 0u ||
        (flags & 0x800u) != 0u || (flags & 0x6000u) == 0u ||
        (flags & 0x200u) == 0u) {
        return;
    }
    void* const cop = At<void*>(ai, 0xdc);
    if (cop == nullptr) {
        return;
    }
    using SayFn = void NFS_THISCALL(void* self, int code);
    Slot<SayFn>(cop, 0x98)(cop, 8);
    ::nfs::CodeAt<CallFn>(0x00717740u)(At<void*>(ai, 0xd8),
                                       At<void*>(ai, 0xdc), 0, 4);
    At<unsigned>(self, 0x24) |= 0x800u;
}

}  // namespace nfs::audio

namespace nfs::audio {
// ---------------------------------------------------------------------------
// 0x0071CB10, 362 bytes (SoundAI::ResetPursuit in the reference map).
// thiscall, `ret 0x4`. The four timers at +0x1FC, +0x200, +0x208 and +0x204
// run slot +0x14, and the one at +0x20C too when the byte is set. The
// history at 0x00992718 (0x004BA9E0) and the list at 0x009933E4
// (0x007053D0) are reset, the state goes to 1 (+0x138) and 5 (+0x1D8), and
// while pursuers remain at +0x5C the first entry's key is removed
// (0x007159D0). The word block at +0xEC goes back to the pool at 0x00925B30
// and the pursuit's counters are cleared; +0x228 takes the tick and +0x1D4
// ends at 2.
void NFS_THISCALL Reset_71cb10(void* self, unsigned char all) {
    auto* const soundAI = static_cast<::nfs::audio::SoundAI*>(self);
    Slot<PlainFn>(soundAI->field_1fc, 0x14)(soundAI->field_1fc);
    Slot<PlainFn>(soundAI->field_200, 0x14)(soundAI->field_200);
    Slot<PlainFn>(soundAI->field_208, 0x14)(soundAI->field_208);
    Slot<PlainFn>(soundAI->field_204, 0x14)(soundAI->field_204);
    if (all != 0) {
        Slot<PlainFn>(soundAI->field_20c, 0x14)(soundAI->field_20c);
    }
    ::nfs::audio::SharedSpeechHistory().ResetUsage();
    ::nfs::Named<PlainFn>(&::nfs::stl::ListClear_7053d0)(&::nfs::audio::SharedSpeechEvents().events);
    soundAI->field_138 = 1;
    soundAI->field_1d8 = 5;
    At<unsigned char>(self, 0x15d) = 0;
    unsigned* const first = At<unsigned*>(self, 0x5c);
    using RemoveFn = void NFS_THISCALL(void* self, unsigned key);
    while (At<unsigned char*>(self, 0x5c) != nullptr &&
           (static_cast<int>(At<unsigned char*>(self, 0x60) -
                             At<unsigned char*>(self, 0x5c)) >> 3) != 0) {
        ::nfs::Named<RemoveFn>(&::nfs::audio::Remove_7159d0)(self, *first);
    }
    soundAI->field_dc = nullptr;
    unsigned char* const words = At<unsigned char*>(self, 0xec);
    if (words != nullptr) {
        using FreeFn = void NFS_THISCALL(void* pool, void* block,
                                         unsigned size, const char* tag);
        const unsigned bytes = static_cast<unsigned>(
            (static_cast<int>(At<unsigned char*>(self, 0xf4) - words) >> 2)
            << 2);
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem, words, bytes, nullptr);
    }
    At<unsigned>(self, 0xec) = 0u;
    At<unsigned>(self, 0xf0) = 0u;
    At<unsigned>(self, 0xf4) = 0u;
    At<unsigned>(self, 0x130) = 0u;
    At<unsigned>(self, 0x134) = 0u;
    At<unsigned>(self, 0xfc) = 0u;
    soundAI->field_100 = 0u;
    At<int>(self, 0x228) = NFS_OBJ(publishedWorldClockTicks);
    soundAI->field_224 = 0u;
    soundAI->field_220 = 0u;
    soundAI->field_218 = 0u;
    soundAI->field_214 = 0u;
    soundAI->field_210 = 0u;
    soundAI->field_21c = 0u;
    soundAI->field_1f8 = 0;
    soundAI->field_1e8 = 0u;
    At<unsigned>(self, 0x54) = 0u;
    soundAI->field_13c = 0u;
    At<unsigned>(self, 0x14c) = 0u;
    At<unsigned>(self, 0x150) = 0u;
    soundAI->field_154 = 0u;
    At<int>(self, 0x1d4) = 2;
}

}  // namespace nfs::audio



namespace nfs::audio {
namespace {
using NextFn = void NFS_THISCALL(void* self, int state);

}  // namespace

// ---------------------------------------------------------------------------
// 0x0071E8A0, 339 bytes. thiscall, bare `ret`. Nothing happens without a
// target at +0x130 of the speech AI at 0x00993CC8, in state 999 at +0x138,
// or in state 1 while the target's slot +0x60 is below 0x008B0E70 (mask
// 0x05, `jnp`).
//
// The list headed at +0x18 is drained from the front: each node's key at
// +0x14 names a cop (0x00708430), which, when found, takes +0x8, +0x10
// and a draw of 0x00715610 through slot +0xB0; the node is unlinked,
// returned to the pool at 0x00925B30 and counted off +0x1C. With a
// listener at 0x0092D884, the object behind 0x0092D87C is walked through
// slots +0x4 and +0x54 and handed +0x78 by slot +0x34.
//
// 0x0071A770 runs; unless bit 6 of +0x4C is set, so do eight more
// passes. +0x28 takes the sign-extended half-word at +0x148 of the AI.
void NFS_THISCALL Refresh_71e8a0(void* self) {
    using ReachFn = long double NFS_THISCALL(void* self);
    using DrawFn = void* NFS_THISCALL(void* self, int mode);
    using TellFn = void NFS_THISCALL(void* self, int first, int second,
                                     void* drawn);
    using FreeFn = void NFS_THISCALL(void* pool, void* block, unsigned size,
                                     const char* tag);
    using NextFn = void* NFS_THISCALL(void* self);
    using HandFn = void NFS_THISCALL(void* self, void* value);
    void* const ai = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    void* const target = At<void*>(ai, 0x130);
    if (target == nullptr) {
        return;
    }
    if (At<int>(ai, 0x138) == 1 &&
        Slot<ReachFn>(target, 0x60)(target) < NFS_OBJ(sharedFloatHalf)) {
        return;
    }
    if (At<int>(ai, 0x138) == 999) {
        return;
    }
    unsigned char* node = At<unsigned char*>(At<void*>(self, 0x18), 0x0);
    while (node != At<unsigned char*>(self, 0x18)) {
        void* const cop =
            ::nfs::audio::SoundAI::FindCopById(ai, At<int>(node, 0x14));
        if (cop != nullptr) {
            void* const table = *static_cast<void**>(cop);
            void* const drawn = ::nfs::audio::PursuitSpeechFlow::SelectPursuer(ai, 0);
            At<TellFn*>(table, 0xb0)(cop, At<int>(node, 0x8),
                                     At<int>(node, 0x10), drawn);
        }
        if (node != At<unsigned char*>(self, 0x18)) {
            At<void*>(At<void*>(node, 0x4), 0x0) = At<void*>(node, 0x0);
            At<void*>(At<void*>(node, 0x0), 0x4) = At<void*>(node, 0x4);
            ::nfs::memory::FastMemFree(
                ::nfs::memory::kFastMem, node, 0x18u, nullptr);
            At<int>(self, 0x1c) -= 1;
        }
        if (At<int>(self, 0x1c) == 0) {
            break;
        }
        node = At<unsigned char*>(At<void*>(self, 0x18), 0x0);
    }
    if (Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) != 0u) {
        void* const owner = *Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
        if (owner != nullptr) {
            void* const inner = Slot<NextFn>(owner, 0x4)(owner);
            void* const sink = Slot<NextFn>(inner, 0x54)(inner);
            Slot<HandFn>(sink, 0x34)(sink,
                                     static_cast<unsigned char*>(self) + 0x78);
        }
    }
    ::nfs::Named<PlainFn>(&::nfs::audio::PickTalkingCop_71a770)(self);
    if ((At<unsigned char>(self, 0x4c) & 0x40u) == 0u) {
        ::nfs::Named<PlainFn>(&::nfs::audio::Engage_715250)(self);
        ::nfs::Named<PlainFn>(&::nfs::audio::Watch_70a760)(self);
        ::nfs::Named<PlainFn>(&::nfs::audio::TrackHeadingReversal_70a840)(self);
        ::nfs::Named<PlainFn>(&::nfs::audio::Prompt_71a940)(self);
        ::nfs::Named<PlainFn>(&::nfs::audio::Spot_71abb0)(self);
        ::nfs::Named<PlainFn>(&::nfs::audio::Surround_71ae40)(self);
        ::nfs::Named<PlainFn>(&::nfs::audio::Track_70ab30)(self);
        ::nfs::Named<PlainFn>(&::nfs::sweep28::NotifyNearby_707f90)(self);
    }
    At<int>(self, 0x28) = At<short>(ai, 0x148);
}

}  // namespace nfs::audio

namespace nfs::audio {
// ---------------------------------------------------------------------------
// 0x0071EF50, 606 bytes. thiscall, bare `ret`. Every exit but one drops
// bit 28 of +0x24; the one that keeps it is the random cop coming back
// null. The speech AI is at 0x00993CC8.
//
// Bit 0 of +0x24 clear: with more than one call at +0x30 and a second
// cop (0x00715610 with 2), a draw above 0x008B0E70 runs that cop's slot
// +0x174 and anything else hands the dispatcher at +0xD8 to 0x00717AE0.
// Otherwise the dispatcher files a 0x10-byte record through 0x00713B20:
// its +0xC, its slot +0x78, 2, and 1 or 8 by the AI's signed byte at
// +0x15C being at most 1. The first cop (0x00715610 with 1) then runs
// slot +0x160 unless its slot +0x1A0 answers.
//
// Bit 0 set and bit 8 set: without a roadblock (0x00704E00) holding more
// than one (its slot +0x48, a signed half-word), 0x0071DAC0 takes +0x28.
// Otherwise the cop of 0x00708270, or the second cop, runs slot +0x164,
// and with neither 0x0071DAA0 runs.
//
// Bit 0 set and bit 8 clear: unless the speech manager at 0x00992230 is
// on event 0x4D or 0x4E (+0x8 of its +0x88), a draw above 0x008B0E70
// hands a random active cop (0x007153B0 with 1 and 0) to 0x007176D0 on
// the dispatcher and runs its slot +0x16C. Otherwise an empty record is
// filed as 0x0071DAA0 files it.
void NFS_THISCALL Reply_71ef50(void* self) {
    auto* const object = static_cast<::nfs::audio::Class_008B1F28*>(self);
    using DrawFn = long double(float scale);
    using ObjectFn = void* NFS_THISCALL(void* self);
    using FlagFn = unsigned char NFS_THISCALL(void* self);
    using WordFn = unsigned NFS_THISCALL(void* self);
    using CountFn = short NFS_THISCALL(void* self);
        using StateFn = void(int state);
    using AnswerFn = void();
    using HandFn = void NFS_THISCALL(void* self, void* cop, int flag);
    void* const ai = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    const unsigned flags = object->field_24;
    if ((flags & 1u) == 0u) {
        void* const lead = ::nfs::audio::PursuitSpeechFlow::SelectPursuer(ai, 1);
        void* const second = ::nfs::audio::PursuitSpeechFlow::SelectPursuer(ai, 2);
        if (At<int>(self, 0x30) > 1 && second != nullptr) {
            if (::nfs::Named<DrawFn>(&::nfs::math::RandomScaled)(1.0f) >
                NFS_OBJ(sharedFloatHalf)) {
                Slot<PlainFn>(second, 0x174)(second);
            } else {
                ::nfs::CodeAt<PlainFn>(0x00717ae0u)(At<void*>(ai, 0xd8));
            }
            object->field_24 &= 0xefffffffu;
            return;
        }
        void* const dispatch = At<void*>(ai, 0xd8);
        unsigned record[4];
        record[0] = At<unsigned>(dispatch, 0xc);
        record[1] = Slot<WordFn>(dispatch, 0x78)(dispatch);
        const signed char level =
            At<signed char>(Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI())), 0x15c);
        record[2] = 2u;
        record[3] = level <= 1 ? 1u : 8u;
        reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        0x10u, reinterpret_cast<const void*>(record),
        static_cast<unsigned>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::StaticRoadblock_DispRBUpdate)), static_cast<unsigned>(NFS_AT(bss_009926F4)), reinterpret_cast<void*>(dispatch)));
        if (Slot<FlagFn>(lead, 0x1a0)(lead) == 0) {
            Slot<PlainFn>(lead, 0x160)(lead);
        }
        object->field_24 &= 0xefffffffu;
        return;
    }
    if ((flags & 0x100u) != 0u) {
        if (::nfs::Named<ObjectFn>(&::nfs::audio::GetRoadblock_704e00)(ai) == nullptr) {
            ::nfs::Named<StateFn>(&::nfs::sweep28::PickCount_71dac0)(At<int>(self, 0x28));
            object->field_24 &= 0xefffffffu;
            return;
        }
        void* const roadblock = ::nfs::Named<ObjectFn>(&::nfs::audio::GetRoadblock_704e00)(ai);
        if (Slot<CountFn>(roadblock, 0x48)(roadblock) <= 1) {
            ::nfs::Named<StateFn>(&::nfs::sweep28::PickCount_71dac0)(At<int>(self, 0x28));
            object->field_24 &= 0xefffffffu;
            return;
        }
        void* cop = ::nfs::Named<ObjectFn>(&::nfs::sweep28::FindAccepted_708270)(ai);
        if (cop == nullptr) {
            cop = ::nfs::audio::PursuitSpeechFlow::SelectPursuer(ai, 2);
        }
        if (cop != nullptr) {
            Slot<PlainFn>(cop, 0x164)(cop);
        } else {
            ::nfs::CodeAt<AnswerFn>(0x0071daa0u)();
        }
        object->field_24 &= 0xefffffffu;
        return;
    }
    bool chasing = false;
    void* const speech = NFS_OBJ(bss_00992230);
    if (speech != nullptr) {
        void* const event = At<void*>(speech, 0x88);
        if (event != nullptr && At<int>(event, 0x8) == 0x4d) {
            chasing = true;
        } else {
            void* const again = At<void*>(speech, 0x88);
            if (again != nullptr && At<int>(again, 0x8) == 0x4e) {
                chasing = true;
            }
        }
    }
    if (::nfs::Named<DrawFn>(&::nfs::math::RandomScaled)(1.0f) >
            NFS_OBJ(sharedFloatHalf) &&
        !chasing) {
        void* const cop = ::nfs::audio::PursuitSpeechFlow::SelectActive(ai, 1, 0);
        if (cop == nullptr) {
            return;
        }
        ::nfs::CodeAt<HandFn>(0x007176d0u)(At<void*>(ai, 0xd8), cop, 1);
        Slot<PlainFn>(cop, 0x16c)(cop);
        object->field_24 &= 0xefffffffu;
        return;
    }
    const unsigned char empty = 0;
    reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        1u, reinterpret_cast<const void*>(&empty),
        static_cast<unsigned>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::ExtraCops_RBWarning)), static_cast<unsigned>(NFS_AT(bss_009923AC)), nullptr));
    object->field_24 &= 0xefffffffu;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0071aff0, nfs::audio::Answer_71aff0);
NFS_DIAGNOSTIC_CODE(0x0071aff0, nfs::audio::Answer_71aff0);
NFS_BIND_CODE(0x0071cb10, nfs::audio::Reset_71cb10);
NFS_DIAGNOSTIC_CODE(0x0071cb10, nfs::audio::Reset_71cb10);
NFS_BIND_CODE(0x0071e8a0, nfs::audio::Refresh_71e8a0);
NFS_DIAGNOSTIC_CODE(0x0071e8a0, nfs::audio::Refresh_71e8a0);
NFS_BIND_CODE(0x0071ef50, nfs::audio::Reply_71ef50);
NFS_DIAGNOSTIC_CODE(0x0071ef50, nfs::audio::Reply_71ef50);
