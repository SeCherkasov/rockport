#include "game/audio/speech/current_sound_ai.h"
#include "game/sim/dispatcher.h"
#include "game/audio/state/audio_feature_gates.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/audio/legacy/audiomem.h"
#include "game/audio/legacy/class_008b24e4.h"
#include "game/memory/allocation/heap.h"
#include "game/memory/legacy/memory.h"
#include "game/string/string.h"
#include "game/audio/speech/speech_flow_controller.h"
#include "game/audio/speech/speech_speechflow.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::frontend {
void NFS_THISCALL Hermes_Message_Deliver(void* self);
}  // namespace nfs::frontend
namespace nfs::sim {
}  // namespace nfs::sim



// ApplyMode, Classify, Enter, Note and others, zSpeech.obj.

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

// ---------------------------------------------------------------------------
// 0x00701010, 89 bytes. thiscall, `ret 0x4`. `listener` leaves the list of
// our +0x48 subobject (none for none; 0x006F8150, cdecl). When the record
// at +0x204 holds a nonzero +0x60, the listener's slot +0x04 answers an
// object whose slot +0x34 answers a key; if the sorted map at +0x58 finds
// that key as the very value held (0x004CCA50, thiscall, `ret 0x4`), the
// record's +0x60 is cleared.
void NFS_THISCALL Remove_701010(void* self, void* listener) {
    auto* const object_obj = static_cast<::nfs::audio::Class_008B24E4*>(self);
    using ObjectFn = void* NFS_THISCALL(void* self);
    using KeyFn = unsigned NFS_THISCALL(void* self);
    using FindFn = unsigned NFS_THISCALL(void* self, unsigned key);
    const unsigned address = reinterpret_cast<unsigned>(self);
    sim::SimulationDispatcher::RemoveObjectListener(
        address != 0u ? address + 0x48u : 0u, listener);
    const unsigned held = At<unsigned>(object_obj->field_204, 0x60);
    if (held == 0u) {
        return;
    }
    void* const object = Slot<ObjectFn>(listener, 0x4)(listener);
    const unsigned key = Slot<KeyFn>(object, 0x34)(object);
    if (::nfs::CodeAt<FindFn>(0x004cca50u)(
            static_cast<unsigned char*>(self) + 0x58, key) == held) {
        At<unsigned>(object_obj->field_204, 0x60) = 0u;
    }
}
namespace {

using PlainFn = void NFS_THISCALL(void* self);
using AnswerFn = unsigned NFS_THISCALL(void* self);
using TakeFn = void NFS_THISCALL(void* self, unsigned value);

}  // namespace

// ---------------------------------------------------------------------------
// 0x00701090, 223 bytes. thiscall, bare `ret`; called from 0x00721560
// (SoundAI::OnTask in the reference map). With 0x008F8700 set and the byte
// at +0x54 not negative, the state at +0x138 steps the two players at
// +0x1FC and +0x200:
//   1: +0x1FC's slot +0x04 runs; once its slot +0x08 answers nonzero, the
//      state becomes 2 and +0x200's slot +0x0C gets 0;
//   2 and 5: +0x200's slot +0x0C gets 0x14D when its slot +0x08 answers
//      nonzero, and its slot +0x04 runs;
//   666: with +0x130 set and +0x1D4 equal to 1, +0x200's slot +0x0C gets 3
//      unless its slot +0x10 already answers 3, and its slot +0x04 runs.
// The player at +0x20C has its slot +0x04 run every time, as a tail jump.
void NFS_THISCALL Step_701090(void* self) {
    auto* const object = static_cast<::nfs::audio::Class_008B24E4*>(self);
    using PlainFn = void NFS_THISCALL(void* self);
    using ByteFn = unsigned char NFS_THISCALL(void* self);
    using AnswerFn = unsigned NFS_THISCALL(void* self);
    using TakeFn = void NFS_THISCALL(void* self, unsigned value);
    if (*reinterpret_cast<const unsigned*>(NFS_ADDR(::nfs::audio::AudioGates().speechEnabled)) != 0u &&
        At<signed char>(self, 0x54) >= 0) {
        const int state = At<int>(self, 0x138);
        if (state == 1) {
            void* const first = object->field_1fc;
            Slot<PlainFn>(first, 0x4)(first);
            void* const again = object->field_1fc;
            if (Slot<ByteFn>(again, 0x8)(again) != 0) {
                void* const player = object->field_200;
                At<int>(self, 0x138) = 2;
                Slot<TakeFn>(player, 0xc)(player, 0u);
            }
        } else if (state == 2 || state == 5) {
            void* const player = object->field_200;
            if (Slot<ByteFn>(player, 0x8)(player) != 0) {
                void* const same = object->field_200;
                Slot<TakeFn>(same, 0xc)(same, 0x14du);
            }
            void* const last = object->field_200;
            Slot<PlainFn>(last, 0x4)(last);
        } else if (state == 666 && object->field_130 != 0u &&
                   At<int>(self, 0x1d4) == 1) {
            void* const player = object->field_200;
            if (Slot<AnswerFn>(player, 0x10)(player) != 3u) {
                void* const same = object->field_200;
                Slot<TakeFn>(same, 0xc)(same, 3u);
            }
            void* const last = object->field_200;
            Slot<PlainFn>(last, 0x4)(last);
        }
    }
    void* const tail = object->field_20c;
    Slot<PlainFn>(tail, 0x4)(tail);
}

// ---------------------------------------------------------------------------
// 0x00704950, 91 bytes. thiscall, `ret 0x4`; called from 0x0071FEC0. The
// byte at +0x59 records whether the event's +0x10 is positive. When it is,
// and the pursuit record at 0x00993CC8 holds a speaker at +0xE0 whose
// slots +0x60 and +0x70 both answer nonzero, the speaker's slot +0x214
// gets 4 by a tail jump.
void NFS_THISCALL Note_704950(void* self, void* event) {
    const bool positive = At<int>(event, 0x10) > 0;
    At<unsigned char>(self, 0x59) = positive;
    void* const pursuit = *reinterpret_cast<void* const*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (pursuit == nullptr || !positive) {
        return;
    }
    using ByteFn = unsigned char NFS_THISCALL(void* self);
    using TakeFn = void NFS_THISCALL(void* self, unsigned value);
    void* const first = At<void*>(pursuit, 0xe0);
    if (first == nullptr || Slot<ByteFn>(first, 0x60)(first) == 0) {
        return;
    }
    void* const second = At<void*>(pursuit, 0xe0);
    if (Slot<ByteFn>(second, 0x70)(second) == 0) {
        return;
    }
    void* const third = At<void*>(pursuit, 0xe0);
    Slot<TakeFn>(third, 0x214)(third, 4u);
}
// ---------------------------------------------------------------------------
// 0x007049D0, 40 bytes. thiscall, `ret 0x4`, the word unused; called from
// 0x00708180. Bit 2 of +0x24 is raised; the pursuit record at 0x00993CC8,
// when it holds a speaker at +0xE0 and its state +0x1D4 is 0, has the
// speaker's slot +0x208 run.
void NFS_THISCALL Raise_7049d0(void* self, unsigned) {
    At<unsigned>(self, 0x24) |= 4u;
    void* const pursuit = *reinterpret_cast<void* const*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    void* const speaker = At<void*>(pursuit, 0xe0);
    if (speaker != nullptr && At<unsigned>(pursuit, 0x1d4) == 0u) {
        using PlainFn = void NFS_THISCALL(void* self);
        Slot<PlainFn>(speaker, 0x208)(speaker);
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00701010, nfs::audio::Remove_701010);
NFS_DIAGNOSTIC_CODE(0x00701010, nfs::audio::Remove_701010);
NFS_BIND_CODE(0x00701090, nfs::audio::Step_701090);
NFS_DIAGNOSTIC_CODE(0x00701090, nfs::audio::Step_701090);
NFS_BIND_CODE(0x00704950, nfs::audio::Note_704950);
NFS_DIAGNOSTIC_CODE(0x00704950, nfs::audio::Note_704950);
NFS_BIND_CODE(0x007049d0, nfs::audio::Raise_7049d0);
NFS_DIAGNOSTIC_CODE(0x007049d0, nfs::audio::Raise_7049d0);
