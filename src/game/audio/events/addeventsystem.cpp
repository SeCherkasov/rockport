#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/speech/speech_code_groups.h"
#include "game/math/sampling/average.h"
#include "game/race/parameters/race_parameters.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/effects/eaxaemsmanager.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
}  // namespace nfs::attrib

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::file {
int GetSize(const char* path);
}  // namespace nfs::file
namespace nfs::memory {
unsigned HeapLargestFreeBlock(unsigned flags);
void HeapDumpPool(int pool_index, int unknown_a, int unknown_b);
void* HeapAlloc(unsigned size, unsigned flags);
}  // namespace nfs::memory
namespace nfs::str {
char* Concat(char* dst, const char* head, const char* tail);
}  // namespace nfs::str
namespace nfs::sweep03 {
bool CdeclFindByField8(unsigned key);
unsigned GetHeadField8OrDefault();
}  // namespace nfs::sweep03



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


// 0x0070D750 (Speech::StrategyFlow::CallToPos in the reference map).
// Thiscall (self), void; slot 99 of the table at 0x008B1D98. Every exit but
// one hands the flow a next state through its own slot +0x0C: 0x3E7 when the
// speech owner at 0x00993CC8 is not in mode 2 at +0x138 or is in mode 2 at
// +0x1D4, 0x14D otherwise. The quiet exit is an owner without a speaker at
// +0xDC and nothing at +0x130, or a speaker whose slot +0x60 says no. With no
// speaker but something at +0x130 the original still calls through the null
// speaker; that read is kept. When the speaker's slot +0x1A0 answers, it
// goes straight to 0x14D; otherwise every unit (the object in the second
// word of each eight-byte entry from +0x5C to +0x60) that answers yes at
// +0x1AC and +0x60 and no at +0x1B4 gets reported: event 0x54 picks the
// speaker's slot +0xA8, else slot +0xA4 with the unit, and when the current
// event is 0x54 or 0x56 and code 0x39 of kind 4 is not allowed, the unit's
// slot +0x04 runs.
using NextStateFn = void NFS_THISCALL(void* self, int state);
using AskUnitFn = unsigned char NFS_THISCALL(void* object);
using EventPendingFn = bool(unsigned key);
using CurrentEventFn = unsigned();
using ReportUnitFn = void NFS_THISCALL(void* speaker, void* unit);

void NFS_THISCALL CallToPos_70d750(void* self) {
    void* const owner = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (At<int>(owner, 0x1d4u) == 2 || At<int>(owner, 0x138u) != 2) {
        Slot<NextStateFn>(self, 0xcu)(self, 0x3e7);
        return;
    }
    void* speaker = At<void*>(owner, 0xdcu);
    if (speaker == nullptr) {
        if (At<void*>(owner, 0x130u) == nullptr) {
            return;
        }
        speaker = ::nfs::Opaque(speaker);
    }
    if (Slot<AskUnitFn>(speaker, 0x1a0u)(speaker) != 0) {
        Slot<NextStateFn>(self, 0xcu)(self, 0x14d);
        return;
    }
    speaker = At<void*>(owner, 0xdcu);
    if (Slot<AskUnitFn>(speaker, 0x60u)(speaker) == 0) {
        return;
    }
    for (unsigned char* entry = At<unsigned char*>(owner, 0x5cu);
         entry != At<unsigned char*>(owner, 0x60u); entry += 0x8) {
        void* unit = At<void*>(entry, 0x4u);
        if (Slot<AskUnitFn>(unit, 0x1acu)(unit) == 0) {
            continue;
        }
        unit = At<void*>(entry, 0x4u);
        if (Slot<AskUnitFn>(unit, 0x60u)(unit) == 0) {
            continue;
        }
        unit = At<void*>(entry, 0x4u);
        if (Slot<AskUnitFn>(unit, 0x1b4u)(unit) != 0) {
            continue;
        }
        const bool pending =
            ::nfs::Named<EventPendingFn>(&::nfs::sweep03::CdeclFindByField8)(0x54u);
        void* const talker = At<void*>(owner, 0xdcu);
        if (pending) {
            Slot<PlainFn>(talker, 0xa8u)(talker);
        } else {
            Slot<ReportUnitFn>(talker, 0xa4u)(talker, At<void*>(entry, 0x4u));
        }
        if (::nfs::Named<CurrentEventFn>(&::nfs::sweep03::GetHeadField8OrDefault)() != 0x54u &&
            ::nfs::Named<CurrentEventFn>(&::nfs::sweep03::GetHeadField8OrDefault)() != 0x56u) {
            continue;
        }
        if (::nfs::audio::SpeechCodeGroups::Contains(0x39, 4) != 0) {
            continue;
        }
        unit = At<void*>(entry, 0x4u);
        Slot<PlainFn>(unit, 0x4u)(unit);
    }
    Slot<NextStateFn>(self, 0xcu)(self, 0x14d);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0070d750, nfs::audio::CallToPos_70d750);
NFS_DIAGNOSTIC_CODE(0x0070d750, nfs::audio::CallToPos_70d750);
