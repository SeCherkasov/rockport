#include "game/audio/speech/speech_event_list.h"
#include "game/audio/speech/speech_eventhistory.h"
#include "game/containers/linked_list.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void NFS_THISCALL PopBack_70b170(void* self);
}  // namespace nfs::audio
namespace nfs::frontend {
void NFS_THISCALL Hermes_Message_Deliver(void* self);
}  // namespace nfs::frontend
namespace nfs::message {
void* NFS_THISCALL InitId_6feef0(void* self);
}  // namespace nfs::message
namespace nfs::stl {
void NFS_THISCALL ListIncsize(void* self, unsigned count);
}  // namespace nfs::stl



// UpdateEntryReading, zSpeech.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00712BF0 -- record what the given entry now reads, either into the running
// log or straight out as an event.
//
// cdecl, two stack arguments, bare `ret`. One caller, 0x0071DFF0. The second
// argument decides which of the two arms runs, and nothing but the value below
// is shared between them.
//
// The value is asked of the object at +0x0C through slot 12 of its vtable and
// is sixteen bits wide; anything above 1 is also kept at 0x00992264. The two
// instructions at 0x00712C1E read that word and write it straight back, which
// does nothing and is not reproduced -- it is what MSVC made of the assignment
// on the path where the object is missing.
//
// The log arm appends to the list at 0x009933E8 by hand: the new link comes
// from 0x00705CD0, the counter is bumped by 0x0070FA10 before the link is
// tied in, and past ten entries 0x0070B170 trims from the front.
void UpdateEntryReading_712bf0(void* entry, unsigned char immediate) {
    using AskFn = unsigned NFS_THISCALL(void* source);
    using CountFn = void NFS_THISCALL(void* owner, unsigned by);
    using TrimFn = void NFS_THISCALL(void* owner);
    using BeginFn = void* NFS_THISCALL(void* post, void* entry);
    using NextFn = void* NFS_THISCALL(void* post);
    using FireFn = void NFS_THISCALL(void* message);

    if (entry == nullptr) {
        return;
    }

    unsigned value = 0;
    void* const source = At<void*>(entry, 0x0c);
    if (source != nullptr) {
        value = ::nfs::CodeAt<AskFn>(
            At<unsigned>(At<void*>(source, 0), 0x30))(source);
        if (static_cast<unsigned short>(value) > 1) {
            Global<unsigned short>(NFS_AT(bss_00992264)) =
                static_cast<unsigned short>(value);
        }
    }

    if (immediate == 0) {
        ::nfs::audio::SharedSpeechHistory().RecordUse(
            At<unsigned>(entry, 0x08), static_cast<unsigned short>(value));

        void* const list = At<void*>(::nfs::audio::SharedSpeechEvents().events.head, 0x00);
        void* const link = ::nfs::containers::NodeList::CreateValueNode(
            list, At<void*>(list, 0x04),
            static_cast<unsigned char*>(entry) + 8);
        ::nfs::Named<CountFn>(&::nfs::stl::ListIncsize)(
            &::nfs::audio::SharedSpeechEvents().events, 1);
        At<void*>(list, 0x04) = link;
        At<void*>(At<void*>(link, 0x04), 0x00) = link;

        if (::nfs::audio::SharedSpeechEvents().events.size > 0xa) {
            ::nfs::Named<TrimFn>(&::nfs::audio::PopBack_70b170)(
                &::nfs::audio::SharedSpeechEvents().events);
        }
        return;
    }

    unsigned char post[0x14];
    void* const first = ::nfs::CodeAt<BeginFn>(0x006fee80u)(post, entry);
    At<unsigned>(first, 0x04) = 0x20d60dbfu;
    ::nfs::Named<FireFn>(&::nfs::frontend::Hermes_Message_Deliver)(first);

    if (At<unsigned>(entry, 0x08) == 0xcc) {
        void* const second = ::nfs::Named<NextFn>(&::nfs::message::InitId_6feef0)(post);
        At<unsigned>(second, 0x04) = 0x20d60dbfu;
        ::nfs::Named<FireFn>(&::nfs::frontend::Hermes_Message_Deliver)(second);
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00712bf0, nfs::audio::UpdateEntryReading_712bf0);
NFS_DIAGNOSTIC_CODE(0x00712bf0, nfs::audio::UpdateEntryReading_712bf0);
