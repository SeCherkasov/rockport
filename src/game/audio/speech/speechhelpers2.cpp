#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/speech/speech_event_list.h"
#include "game/sim/interface_index_storage.h"
#include "game/audio/speech/eax_cop_table.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/math/vectors/vector_constants.h"
#include "game/world/roads/trackstreamer.h"
#include "game/audio/legacy/soundai.h"
#include "game/audio/speech/speech_eventhistory.h"
#include "game/attrib/legacy/speech_speechhashidmap.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/audio/speech/speech_code_group_lists.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/audio/legacy/audiomem.h"
#include "game/memory/allocation/heap.h"
#include "game/memory/legacy/memory.h"
#include "game/string/string.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"
#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void NFS_THISCALL HandleRelease(CollectionHandle* self);
}  // namespace nfs::attrib
namespace nfs::audio {
unsigned char g_EAXIsPaused();
unsigned* Pick_6ff350(unsigned* out, int index);
}  // namespace nfs::audio
namespace nfs::math {
void PublishRampBetweenMarks();
}  // namespace nfs::math
namespace nfs::stl {
void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key);
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::sweep03 {
bool SetOneFlagBit(int index, unsigned* out);
}  // namespace nfs::sweep03
namespace nfs::sweep04 {
unsigned NFS_THISCALL LookupChained_766130(void* self);
}  // namespace nfs::sweep04
namespace nfs::sweep28 {
void* NFS_THISCALL PickHighest_7082f0(void* self, char accept_flagged);
}  // namespace nfs::sweep28



// Construct, FindById, Kick, Release and others, zSpeech.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The interface keyed `key` on the object the keyed table at 0x0092FEB4
// (count at 0x0092FEBC; 0x005D51F0) holds for `name` -- _IList::Find,
// 0x005D59F0, on the object's +0x04 -- or null anywhere along the way.
void* FindInterface(unsigned name, unsigned key) {
    using SearchFn = void*(const void* first, const void* last,
                           unsigned key);
    unsigned char* const first =
        *reinterpret_cast<unsigned char**>(NFS_AT(bss_0092FEB0, __builtin_offsetof(::nfs::copy::Bss_0092FEB0, field_04)));
    void* const node = ::nfs::Named<SearchFn>(&::nfs::stl::FindPairByKey_5d51f0)(
        first, first + *reinterpret_cast<unsigned*>(NFS_AT(bss_0092FEB0, __builtin_offsetof(::nfs::copy::Bss_0092FEB0, count_0C))) * 8u, name);
    if (node == nullptr) {
        return nullptr;
    }
    void* const object = At<void*>(node, 0x4);
    if (object == nullptr) {
        return nullptr;
    }
    using FindFn = void* NFS_THISCALL(void* list, unsigned key);
    return ::nfs::Named<FindFn>(&::nfs::stl::SortedFindValue8)(At<void*>(object, 0x4), key);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00707900, 354 bytes. thiscall, `ret 0x10`, the answer is `self`. The
// four words go to +0x0C, +0x10, +0x14 and +0x18; the base table 0x008B1D98
// is replaced by 0x008B1FA0. +0x1C and +0x68 take the triple at
// 0x008A2FB4, +0x30 is 1.0, +0x44 and +0x4C the tick (read twice), +0x60
// and +0x64 are 0x6B, and the rest from +0x28 to +0x5C is cleared --
// +0x04 and +0x08 are left as they were. With a name in the second word,
// the interface keyed 0x00403700 on the object it names gives through its
// slot +0x48 an object whose 0x00766130 (thiscall) answer, when not 0x6B,
// goes to +0x60; the original asks it twice.
void* NFS_THISCALL Construct_707900(void* self, unsigned first,
                                    unsigned name, unsigned third,
                                    unsigned fourth) {
    unsigned char* const base = static_cast<unsigned char*>(self);
    At<unsigned>(base, 0xc) = first;
    At<unsigned>(base, 0x0) = NFS_AT(rdata_008B1D98);
    At<unsigned>(base, 0x10) = name;
    At<unsigned>(base, 0x14) = third;
    At<unsigned>(base, 0x18) = fourth;
    At<unsigned>(base, 0x1c) = ::nfs::math::vectorConstants.ZeroVectorBits(0);
    At<unsigned>(base, 0x20) = ::nfs::math::vectorConstants.ZeroVectorBits(1);
    At<unsigned>(base, 0x24) = ::nfs::math::vectorConstants.ZeroVectorBits(2);
    At<unsigned>(base, 0x28) = 0u;
    At<unsigned>(base, 0x2c) = 0u;
    At<unsigned>(base, 0x30) = 0x3f800000u;  // 1.0f
    At<unsigned char>(base, 0x34) = 0;
    At<unsigned char>(base, 0x35) = 0;
    At<unsigned char>(base, 0x36) = 0;
    At<unsigned>(base, 0x0) = NFS_AT(rdata_008B1FA0);
    At<unsigned>(base, 0x38) = 0u;
    At<unsigned char>(base, 0x3c) = 0;
    At<unsigned char>(base, 0x3d) = 0;
    At<unsigned char>(base, 0x3e) = 0;
    At<unsigned>(base, 0x40) = 0u;
    const unsigned* const tick = reinterpret_cast<const unsigned*>(
        NFS_AT(publishedWorldClockTicks));
    At<unsigned>(base, 0x44) = *tick;
    At<unsigned>(base, 0x48) = 0u;
    At<unsigned>(base, 0x4c) = *tick;
    At<unsigned>(base, 0x50) = 0u;
    At<unsigned>(base, 0x54) = 0u;
    At<unsigned>(base, 0x58) = 0u;
    At<unsigned>(base, 0x5c) = 0u;
    At<unsigned>(base, 0x60) = 0x6bu;
    At<unsigned>(base, 0x64) = 0x6bu;
    At<unsigned>(base, 0x68) = ::nfs::math::vectorConstants.ZeroVectorBits(0);
    At<unsigned>(base, 0x6c) = ::nfs::math::vectorConstants.ZeroVectorBits(1);
    At<unsigned>(base, 0x70) = ::nfs::math::vectorConstants.ZeroVectorBits(2);
    if (name == 0u) {
        return self;
    }
    void* const found = FindInterface(name, CodeAddress(0x00403700u));
    if (found == nullptr) {
        return self;
    }
    using ObjectFn = void* NFS_THISCALL(void* self);
    void* const object =
        At<ObjectFn*>(*static_cast<void**>(found), 0x48)(found);
    using KindFn = unsigned NFS_THISCALL(void* self);
    if (object != nullptr &&
        ::nfs::Named<KindFn>(&::nfs::sweep04::LookupChained_766130)(object) != 0x6bu) {
        At<unsigned>(base, 0x60) =
            ::nfs::Named<KindFn>(&::nfs::sweep04::LookupChained_766130)(object);
    }
    return self;
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

using PlainFn = void NFS_THISCALL(void* self);
using FlagFn = void NFS_THISCALL(void* self, unsigned value);
using AnswerFn = unsigned NFS_THISCALL(void* self);

// The seconds since `stamp`: the tick at 0x00925AE8 less the stamp, taken
// as a signed count and scaled by 0x00890984 without rounding, as the
// original's `fild`/`fmul` leaves it for what follows.
long double SecondsSince(unsigned stamp) {
    const int ticks = static_cast<int>(Global<unsigned>(NFS_AT(publishedWorldClockTicks)) - stamp);
    return static_cast<long double>(ticks) * NFS_OBJ(sharedQuarterMillisecond);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00709A70, 518 bytes. cdecl, bare `ret`. The argument goes to 0x00992254
// and the half-word at 0x00992260 is cleared; the mode at 0x00992234 picks
// the rest.
//
// Mode 3 only runs slot +0x20 of the stream table at 0x0099222C, when it
// and the flag at 0x008F8704 are set. Mode 1 does the same and then goes
// on only with the object at 0x00992230 and the flag at 0x008F8700 set:
// 0x00992258 takes 65535 while EAX is paused and otherwise the seconds
// since the stamp 0x006FF350 picks for index 1; 0x00704570 runs; and when
// the array at 0x00993C4C holds forty-four-byte records and 0x009AAB5C is
// below 0x00901BC4 -- `test ah,0x1`, so an unordered pair counts as below
// -- bit 0 of the half-word at +0x3E is cleared on every object in the
// four vectors from 0x00993398 (twenty bytes apart), the high-water mark
// at 0x00993F20 is raised to the array's size (0x004B68C0) when it has
// grown past it, and slot +0x2C of 0x00992230 runs with 0. Slot +0x20 of
// 0x00992230 follows on every mode-1 path past the flags. Last, with
// 0x00992224 set, each node of the list at 0x009933E8 whose id (+0x08) is
// in the event history at 0x00992718 (0x004CB3F0, thiscall, `ret 0x4`)
// has a collection handle bound on its key and released at once: the bind
// takes a reference, so a stale collection is reloaded by the pair.
void Update_709a70(unsigned value) {
    NFS_OBJ(bss_00992254) = value;
    const unsigned mode = ::nfs::audio::SpeechManagerPhase();
    NFS_OBJ(bss_00992260, .field_00) = 0u;
    if (mode == 3u) {
        void* const streams = NFS_OBJ(bss_0099222C);
        if (streams != nullptr && Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().speechModuleEnabled)) != 0u) {
            Slot<PlainFn>(streams, 0x20)(streams);
        }
        return;
    }
    if (mode != 1u) {
        return;
    }
    void* const streams = NFS_OBJ(bss_0099222C);
    if (streams != nullptr && Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().speechModuleEnabled)) != 0u) {
        Slot<PlainFn>(streams, 0x20)(streams);
    }
    if (NFS_OBJ(bss_00992230) == nullptr ||
        Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().speechEnabled)) == 0u) {
        return;
    }
    using PausedFn = unsigned char();
    if (::nfs::Named<PausedFn>(&::nfs::audio::g_EAXIsPaused)() != 0) {
        Global<unsigned>(NFS_AT(bss_00992258)) = 0x477fff00u;  // 65535.0f
    } else {
        using PickFn = unsigned*(unsigned* out, int index);
        unsigned picked;
        const unsigned stamp =
            *::nfs::Named<PickFn>(&::nfs::audio::Pick_6ff350)(&picked, 1);
        NFS_OBJ(bss_00992258) =
            static_cast<float>(SecondsSince(stamp));
    }
    using StepFn = void();
    ::nfs::Named<StepFn>(&::nfs::math::PublishRampBetweenMarks)();
    const bool late =
        Global<float>(NFS_ADDR(::nfs::world::TrackStreamer::Current().field_18c)) >= NFS_OBJ(data_00901BC4);
    const unsigned char* begin = Global<unsigned char*>(NFS_AT(bss_00993C44, __builtin_offsetof(::nfs::copy::Bss_00993C44, field_08)));
    if (begin != nullptr &&
        (Global<unsigned char*>(NFS_AT(bss_00993C44, __builtin_offsetof(::nfs::copy::Bss_00993C44, field_0C))) - begin) / 44 != 0 && !late) {
        for (unsigned index = 0; index < SpeechCodeGroupListCount; ++index) {
            auto* const first = ::nfs::OpaqueAt<void**>(SpeechCodeGroupFirstSlot(index));
            auto* const last = reinterpret_cast<void***>(reinterpret_cast<Address>(first) + sizeof(void*));
            void** item = *first;
            if (item == *last) {
                continue;
            }
            do {
                void* const object = *item;
                const unsigned flags = At<unsigned short>(object, 0x3e);
                if ((flags & 1u) != 0u) {
                    At<unsigned short>(object, 0x3e) =
                        static_cast<unsigned short>(flags & 0xfffeu);
                }
                ++item;
            } while (item != *last);
        }
        begin = Global<unsigned char*>(NFS_AT(bss_00993C44, __builtin_offsetof(::nfs::copy::Bss_00993C44, field_08)));
        if (begin != nullptr) {
            const unsigned size = static_cast<unsigned>(
                (Global<unsigned char*>(NFS_AT(bss_00993C44, __builtin_offsetof(::nfs::copy::Bss_00993C44, field_0C))) - begin) / 44);
            if (size > NFS_OBJ(bss_00993F20)) {
                NFS_OBJ(bss_00993F20) =
                    ::nfs::CodeAt<AnswerFn>(0x004b68c0u)(
                        reinterpret_cast<void*>(NFS_AT(bss_00993C44, 0x4)));
            }
        }
        void* const speech = NFS_OBJ(bss_00992230);
        Slot<FlagFn>(speech, 0x2c)(speech, 0u);
    }
    void* const speech = NFS_OBJ(bss_00992230);
    Slot<PlainFn>(speech, 0x20)(speech);
    if (Global<unsigned>(NFS_AT(bss_00992224)) == 0u) {
        return;
    }
    for (void* node = *Global<void**>(NFS_ADDR(::nfs::audio::SharedSpeechEvents().events.head));
         node != ::nfs::audio::SharedSpeechEvents().events.head;
         node = *static_cast<void**>(node)) {
        const unsigned id = At<unsigned>(node, 0x8);
        if (::nfs::audio::SharedSpeechHistory().FindUsage(id) == nullptr) {
            continue;
        }
        // 0x004CB270, thiscall, `ret 0x4`: the two zeros pushed ahead of it
        // belong to the bind (0x004B8880, thiscall, `ret 0xc`).
        using ReleaseFn =
            void NFS_THISCALL(::nfs::attrib::CollectionHandle* self);
        ::nfs::attrib::CollectionHandle handle;
        ::nfs::attrib::CollectionHandle::BindSpeech(
            &handle, ::nfs::attrib::SpeechHashIDMap::Lookup(id));
        ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&handle);
    }
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {using ObjectFn = void* NFS_THISCALL(void* self);

// The sound AI.
void* SoundAi() {
    return Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x0070A760, 215 bytes. thiscall, bare `ret`. Only with the AI's
// half-word +0x148 above zero and a first entry in the list at 0x0092D87C
// (count at 0x0092D884). That entry's slot +0x04, the answer's slot +0x54
// and its slot +0x3C (thiscall, `ret 0x4`) fill a three-float vector, and
// its second component not below 0x00890968 (`test ah,0x5` with `jnp`)
// only stamps +0x38 with the tick. Below it, once the seconds since +0x38
// are not below the AI attribute's +0x5C (`test ah,0x1`), the closest cop
// (0x00708390 with 1, 1) gets its slot +0x188 with 2 when the AI's +0x108
// is above the attribute's +0x70 and 1 otherwise.
void NFS_THISCALL Watch_70a760(void* self) {
    void* const ai = SoundAi();
    if (At<short>(ai, 0x148) <= 0 || Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) == 0u) {
        return;
    }
    void* const entry = *Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
    if (entry == nullptr) {
        return;
    }
    void* const outer = Slot<ObjectFn>(entry, 0x4)(entry);
    void* const inner = Slot<ObjectFn>(outer, 0x54)(outer);
    float vector[3];
    using FillFn = void NFS_THISCALL(void* self, float* out);
    Slot<FillFn>(inner, 0x3c)(inner, vector);
    if (!(vector[1] < NFS_OBJ(sharedFloatZero))) {
        At<unsigned>(self, 0x38) = Global<unsigned>(NFS_AT(publishedWorldClockTicks));
        return;
    }
    if (!(SecondsSince(At<unsigned>(self, 0x38)) >=
          At<float>(At<void*>(ai, 0x184), 0x5c))) {
        return;
    }
    void* const cop = ::nfs::audio::SoundAI::FindClosestCop(ai, 1, 1);
    if (cop == nullptr) {
        return;
    }
    const unsigned level =
        At<float>(ai, 0x108) > At<float>(At<void*>(ai, 0x184), 0x70) ? 2u
                                                                     : 1u;
    Slot<FlagFn>(cop, 0x188)(cop, level);
}

}  // namespace nfs::audio

namespace nfs::audio {
// ---------------------------------------------------------------------------
// 0x0070AB30, 138 bytes. thiscall, bare `ret`. Only with the AI's
// half-word +0x148 at one or more and the seconds since its +0x21C not
// below 0x00890D3C (`test ah,0x5` with `jnp`), and only when its +0x1F4
// differs from our +0x48. The closest cop (0x00708390 with 1, 1) must be
// there before +0x48 takes the new value; then, when 0x00701710 turns it
// into a flag bit, the cop's slot +0x150 gets the bit and whether it is
// among our flags at +0x44.
void NFS_THISCALL Track_70ab30(void* self) {
    void* const ai = SoundAi();
    if (At<short>(ai, 0x148) < 1 ||
        SecondsSince(At<unsigned>(ai, 0x21c)) < NFS_OBJ(earlySharedFloatTwo)) {
        return;
    }
    const unsigned value = At<unsigned>(ai, 0x1f4);
    if (At<unsigned>(self, 0x48) == value) {
        return;
    }
    void* const cop = ::nfs::audio::SoundAI::FindClosestCop(ai, 1, 1);
    if (cop == nullptr) {
        return;
    }
    At<unsigned>(self, 0x48) = value;
    unsigned bit;
    using BitFn = bool(int index, unsigned* out);
    if (!::nfs::Named<BitFn>(&::nfs::sweep03::SetOneFlagBit)(static_cast<int>(value), &bit)) {
        return;
    }
    using BitsFn = void NFS_THISCALL(void* self, unsigned bit,
                                     unsigned char held);
    Slot<BitsFn>(cop, 0x150)(cop, bit, (bit & At<unsigned>(self, 0x44)) != 0u);
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {

using PlainFn = void NFS_THISCALL(void* self);

}  // namespace

// 0x0070AD10, 33 bytes. Unless +0x1D4 is 2, pick the highest entry
// (0x007082F0, thiscall on self, `ret 0x4`: accept flagged 1) and call its
// slot +0xE0 (thiscall, no stack words). The argument is not read.
// thiscall, `ret 0x4`.
using Pick70ad10Fn = void* NFS_THISCALL(void* self, char accept_flagged);

void NFS_THISCALL Kick_70ad10(void* self, unsigned unused) {
    static_cast<void>(unused);
    if (At<int>(self, 0x1d4) == 2) {
        return;
    }
    void* const picked = ::nfs::Named<Pick70ad10Fn>(&::nfs::sweep28::PickHighest_7082f0)(self, 1);
    if (picked != nullptr) {
        Slot<PlainFn>(picked, 0xe0)(picked);
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00707900, nfs::audio::Construct_707900);
NFS_DIAGNOSTIC_CODE(0x00707900, nfs::audio::Construct_707900);
NFS_BIND_CODE(0x00709a70, nfs::audio::Update_709a70);
NFS_DIAGNOSTIC_CODE(0x00709a70, nfs::audio::Update_709a70);
NFS_BIND_CODE(0x0070a760, nfs::audio::Watch_70a760);
NFS_DIAGNOSTIC_CODE(0x0070a760, nfs::audio::Watch_70a760);
NFS_BIND_CODE(0x0070ab30, nfs::audio::Track_70ab30);
NFS_DIAGNOSTIC_CODE(0x0070ab30, nfs::audio::Track_70ab30);
NFS_BIND_CODE(0x0070ad10, nfs::audio::Kick_70ad10);
NFS_DIAGNOSTIC_CODE(0x0070ad10, nfs::audio::Kick_70ad10);
