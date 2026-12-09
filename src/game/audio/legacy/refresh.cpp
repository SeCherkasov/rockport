#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/sim/interface_index_storage.h"
#include "game/audio/legacy/soundai.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void NFS_THISCALL Update_707bf0(void* self);
}  // namespace nfs::audio
namespace nfs::stl {
void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key);
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::sweep28 {
}  // namespace nfs::sweep28



// Advance, Begin, Has, Receive and others, zSpeech.obj.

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
using AnswerFn = unsigned NFS_THISCALL(void* self);
using ByteFn = unsigned char NFS_THISCALL(void* self);

// The sound AI.
void* SoundAi() {
    return Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00709F50, 108 bytes. thiscall, bare `ret`; slot 48 of 0x008B220C (56
// of the merged listing at 0x008B21EC). 0x00707BF0 runs on us first. Then,
// with the sound AI there and not in state 1 (+0x138), and our slot +0x60
// answering a nonzero byte, the object 0x0041AD40 finds for our slot +0x28
// is asked for the interface keyed 0x00404060 (_IList::Find, 0x005D59F0,
// on its +0x04); when that interface's slot +0x34 answers below 0x00890DBC
// (`test ah,0x5` with `jp`) our slot +0x20C runs. The answer is our slot
// +0x28, reached by a tail jump.
unsigned NFS_THISCALL Refresh_709f50(void* self) {
    ::nfs::Named<PlainFn>(&::nfs::audio::Update_707bf0)(self);
    void* const ai = SoundAi();
    if (ai != nullptr && At<unsigned>(ai, 0x138) != 1u &&
        Slot<ByteFn>(self, 0x60)(self) != 0) {
        using PairFn = void*(unsigned key);
        void* const object = ::nfs::CodeAt<PairFn>(0x0041ad40u)(
            Slot<AnswerFn>(self, 0x28)(self));
        using FindFn = void* NFS_THISCALL(void* list, unsigned key);
        void* const found = ::nfs::Named<FindFn>(&::nfs::stl::SortedFindValue8)(
            At<void*>(object, 0x4), CodeAddress(0x00404060u));
        if (found != nullptr) {
            using ValueFn = long double NFS_THISCALL(void* self);
            if (Slot<ValueFn>(found, 0x34)(found) <
                NFS_OBJ(earlySharedFloatEight)) {
                Slot<PlainFn>(self, 0x20c)(self);
            }
        }
    }
    return Slot<AnswerFn>(self, 0x28)(self);
}
namespace {

using ObjectFn = void* NFS_THISCALL(void* self);

}  // namespace

// ---------------------------------------------------------------------------
// 0x0070ABC0, 210 bytes. thiscall, `ret 0x4`. Only a message whose +0x44
// is 0xA1794C23, and only while the AI is in state 2 (+0x138). With a key
// at +0x40 found in the keyed table at 0x0092FEB4 (count at 0x0092FEBC;
// 0x005D51F0), the found object's slot +0x88 goes through 0x00634F00, and
// when table 1 holds that (0x00706410) the closest cop (0x00708390 with
// 0, 1) whose slot +0x70 answers a nonzero byte gets its slot +0xB0 with
// 13, 1.0 and itself. +0x50 then takes the tick and +0x6C the message's
// three words at +0x10.
void NFS_THISCALL Receive_70abc0(void* self, void* message) {
    if (At<unsigned>(message, 0x44) != 0xa1794c23u) {
        return;
    }
    void* const ai = SoundAi();
    if (At<unsigned>(ai, 0x138) != 2u) {
        return;
    }
    const unsigned key = At<unsigned>(message, 0x40);
    if (key != 0u) {
        using SearchFn = void* (const void* first, const void* last,
                                unsigned key);
        unsigned char* const first = Global<unsigned char*>(NFS_AT(bss_0092FEB0, __builtin_offsetof(::nfs::copy::Bss_0092FEB0, field_04)));
        void* const node = ::nfs::Named<SearchFn>(&::nfs::stl::FindPairByKey_5d51f0)(
            first, first + Global<unsigned>(NFS_AT(bss_0092FEB0, __builtin_offsetof(::nfs::copy::Bss_0092FEB0, count_0C))) * 8u, key);
        void* const found = node != nullptr ? At<void*>(node, 0x4) : nullptr;
        if (found != nullptr) {
            using PairFn = void*(void* key);
            using TableFn = void*(unsigned index, void* key);
            void* const pair = ::nfs::CodeAt<PairFn>(0x00634f00u)(
                Slot<ObjectFn>(found, 0x88)(found));
            if (::nfs::CodeAt<TableFn>(0x00706410u)(1u, pair) != nullptr) {
                void* const cop =
                    ::nfs::audio::SoundAI::FindClosestCop(ai, 0, 1);
                if (cop != nullptr && Slot<ByteFn>(cop, 0x70)(cop) != 0) {
                    using SayFn = void NFS_THISCALL(void* self, unsigned id,
                                                    float weight,
                                                    void* source);
                    Slot<SayFn>(cop, 0xb0)(cop, 0xdu, 1.0f, cop);
                }
            }
        }
    }
    At<unsigned>(self, 0x50) = Global<unsigned>(NFS_AT(publishedWorldClockTicks));
    At<unsigned>(self, 0x6c) = At<unsigned>(message, 0x10);
    At<unsigned>(self, 0x70) = At<unsigned>(message, 0x14);
    At<unsigned>(self, 0x74) = At<unsigned>(message, 0x18);
}
namespace {

using TakeFn = void NFS_THISCALL(void* self, int value);

// The first player's interface `key`: the player list at 0x0092D87C (count
// at 0x0092D884) gives its first entry -- none when empty, and the
// original calls through that null all the same -- whose slot +0x04
// answers an object; its list (+0x04) is searched for `key`
// (UTL::COM::Object::_IList::Find, 0x005D59F0, thiscall, `ret 0x4`).
void* FirstPlayerInterface(unsigned key) {
    void* const entry =
        *reinterpret_cast<const unsigned*>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) != 0u
            ? **reinterpret_cast<void** const*>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset))
            : nullptr;
    void* const player = ::nfs::Opaque(entry);
    using ObjectFn = void* NFS_THISCALL(void* self);
    using FindFn = void* NFS_THISCALL(void* list, unsigned key);
    void* const object = Slot<ObjectFn>(player, 0x4)(player);
    return ::nfs::Named<FindFn>(&::nfs::stl::SortedFindValue8)(At<void*>(object, 0x4), key);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x0070ACA0, 107 bytes. thiscall, `ret 0x4`; called from 0x0070D880. Our
// slot +0x0C gets 0x14D. +0x44 becomes what the first player's interface
// 0x00403700 answers at its slot +0x74 times 0x008967E0, or 160.0 without
// one; +0x18 takes the tick, the byte +0x10 is raised and +0x14 takes the
// event's +0x10.
void NFS_THISCALL Begin_70aca0(void* self, void* event) {
    Slot<TakeFn>(self, 0xc)(self, 0x14d);
    void* const found = FirstPlayerInterface(CodeAddress(0x00403700u));
    if (found != nullptr) {
        using WideFn = long double NFS_THISCALL(void* self);
        At<float>(self, 0x44) = static_cast<float>(
            Slot<WideFn>(found, 0x74)(found) *
            *reinterpret_cast<const float*>(NFS_AT(sharedMilesPerHourPerMetrePerSecond)));
    } else {
        At<unsigned>(self, 0x44) = 0x43200000u;
    }
    At<unsigned>(self, 0x18) = *reinterpret_cast<const unsigned*>(NFS_AT(publishedWorldClockTicks));
    At<unsigned char>(self, 0x10) = 1;
    At<unsigned>(self, 0x14) = At<unsigned>(event, 0x10);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00709f50, nfs::audio::Refresh_709f50);
NFS_DIAGNOSTIC_CODE(0x00709f50, nfs::audio::Refresh_709f50);
NFS_BIND_CODE(0x0070abc0, nfs::audio::Receive_70abc0);
NFS_DIAGNOSTIC_CODE(0x0070abc0, nfs::audio::Receive_70abc0);
NFS_BIND_CODE(0x0070aca0, nfs::audio::Begin_70aca0);
NFS_DIAGNOSTIC_CODE(0x0070aca0, nfs::audio::Begin_70aca0);
