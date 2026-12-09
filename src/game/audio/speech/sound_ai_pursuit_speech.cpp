#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/sim/object_index_storage.h"
#include "game/audio/speech/pursuit_speech_receivers.h"
#include "game/race/status/race_publication.h"
#include "game/audio/speech/scheduled_speech_event.h"
#include "game/audio/speech/pursuit_speech_flow.h"
#include "game/audio/legacy/soundai.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/race/parameters/race_parameters.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweepK {
unsigned LostSuspect_71d960(int delay);;
using LostSuspect_71d960Fn = unsigned(int delay);;
unsigned Bailout_71d8f0(int delay);;
using Bailout_71d8f0Fn = unsigned(int delay);;
}  // namespace nfs::sweepK

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void NFS_THISCALL ReportRunRecord_717420(void* self);
void ReleaseVectorTable_70e570();
}  // namespace nfs::audio
namespace nfs::math {
long double RandomScaled(float scale);
}  // namespace nfs::math
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::sweepK {
}  // namespace nfs::sweepK



// SyncPursuitSpeech, zSpeech.obj.

// zSpeech.obj: the speech side of a pursuit starting or ending.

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

// Slot `offset` of the table in the object's first word.
template <class Fn>
Fn* Slot71f6e0(void* object, unsigned offset) {
    return *reinterpret_cast<Fn**>(At<unsigned char*>(object, 0x0) + offset);
}


using Find71f6e0Fn = void* NFS_THISCALL(void* list, unsigned handle);
using Test71f6e0Fn = bool NFS_THISCALL(void* self);
using Plain71f6e0Fn = void NFS_THISCALL(void* self);
using Word71f6e0Fn = void NFS_THISCALL(void* self, unsigned value);
using Clear71f6e0Fn = void();
using Voice71f6e0Fn = int NFS_THISCALL(void* self);
using Random71f6e0Fn = long double(float range);

// 0x0071F6E0, 371 bytes. The speech side of a pursuit changing state.
// Any mode but 1 ends it: every entry of the list at 0x0092CE9C (count at
// 0x0092CEA4, both read again each step) is asked for the interface
// 0x00404FF0 of its word +0x04 (0x005D59F0, `ret 0x4`), and one whose slot
// 0x04 answers true marks the list as busy; the playback is cleared
// (0x0070E570), an idle list picks the line of the word at 0x00992264
// (0x0071D960, cdecl), the object at +0xD8 is reset (0x00717420), +0x138
// becomes 0x29A, +0x1D8 zero and bit 0x200 of +0x54 is cleared. Mode 1
// starts it: the object at +0x20C gets 999 through slot 0x0C; unless the
// race parameters at +0x1968 of 0x0091E000 are a D-Day race (0x005FBD20),
// the object at 0x00992230, if any, stops (slot 0x48) and the playback is
// cleared. A random active cop (0x007153B0, `ret 0x8`) gives through slot
// 0x30 the voice for 0x0071D8F0; without one and with 0x00993CC8 set, a
// pair {bRandom(6) + 3 truncated, 0x10} goes to 0x00713B20. Both leave
// +0x138 at 999. thiscall, one stack word, `ret 0x4`.
// One borrowed pursuit transition. Busy is held across the original clear
// callback; there is no acquired resource or exception cleanup in this view.
class PursuitSpeechTransition {
public:
    explicit PursuitSpeechTransition(void* incoming) : self(incoming) {}

    void ScanParticipants() {
        void** at = Global<void**>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(4u)));
        busy = false;
        if (at != at + Global<int>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(4u)))) {
            do {
                void* const found = ::nfs::Named<Find71f6e0Fn>(&::nfs::stl::SortedFindValue8)(
                    At<void*>(*at, 0x4), CodeAddress(0x00404ff0u));
                if (found != nullptr &&
                    Slot71f6e0<Test71f6e0Fn>(found, 0x4)(found)) {
                    busy = true;
                }
                ++at;
            } while (at != Global<void**>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(4u))) +
                               Global<int>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(4u))));
        }
    }

    void EndPursuit() {
        ::nfs::Named<Clear71f6e0Fn>(&::nfs::audio::ReleaseVectorTable_70e570)();
        if (!busy) {
            ::nfs::Named<::nfs::sweepK::LostSuspect_71d960Fn>(&::nfs::sweepK::LostSuspect_71d960)(
                Global<short>(NFS_AT(bss_00992264)));
        }
        ::nfs::Named<Plain71f6e0Fn>(&::nfs::audio::ReportRunRecord_717420)(At<void*>(self, 0xd8));
        const unsigned flags = At<unsigned>(self, 0x54) & ~0x200u;
        At<unsigned>(self, 0x138) = 0x29a;
        At<unsigned>(self, 0x1d8) = 0;
        At<unsigned>(self, 0x54) = flags;
    }

    void PrepareStart() {
        void* const sink = At<void*>(self, 0x20c);
        Slot71f6e0<Word71f6e0Fn>(sink, 0xc)(sink, 0x3e7);
        void* const race = At<void*>(Global<void*>(::nfs::race::PublishedRaceStatus::Address()), 0x1968);
        if (race == nullptr ||
            !(reinterpret_cast<const ::nfs::race::RaceParameters*>(race)->ReadFlag(0x8cb01abfu, 4u) != 0)) {
            void* const music = NFS_OBJ(bss_00992230);
            if (music != nullptr) {
                Slot71f6e0<Plain71f6e0Fn>(music, 0x48)(music);
            }
            ::nfs::Named<Clear71f6e0Fn>(&::nfs::audio::ReleaseVectorTable_70e570)();
        }
    }

    void AnnounceStart() {
        void* const cop = ::nfs::audio::PursuitSpeechFlow::SelectActive(self, 0, 0);
        if (cop != nullptr) {
            ::nfs::Named<::nfs::sweepK::Bailout_71d8f0Fn>(&::nfs::sweepK::Bailout_71d8f0)(
                Slot71f6e0<Voice71f6e0Fn>(cop, 0x30)(cop));
            At<unsigned>(self, 0x138) = 0x3e7;
            return;
        }
        if (Global<int>(NFS_ADDR(::nfs::audio::CurrentSoundAI())) != 0) {
            unsigned pair[2];
            pair[0] = static_cast<unsigned>(::nfs::math::IntegerConversion::ToInt32(
                ::nfs::Named<Random71f6e0Fn>(&::nfs::math::RandomScaled)(6.0f) +
                NFS_OBJ(sharedFloat3)));
            pair[1] = 0x10;
            reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        8, reinterpret_cast<const void*>(pair),
        static_cast<unsigned>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::AnytimeEvents_Bailout)), static_cast<unsigned>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::AnytimeEvents_Bailout>()), nullptr));
        }
        At<unsigned>(self, 0x138) = 0x3e7;
    }

private:
    void* const self;
    bool busy;
};

}  // namespace

void NFS_THISCALL SoundAI::SynchronizePursuitSpeech(void* self, int mode) {
    PursuitSpeechTransition transition(self);
    if (mode != 1) {
        transition.ScanParticipants();
        transition.EndPursuit();
        return;
    }
    transition.PrepareStart();
    transition.AnnounceStart();
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0071f6e0, nfs::audio::SoundAI::SynchronizePursuitSpeech);
NFS_DIAGNOSTIC_CODE(0x0071f6e0, nfs::audio::SoundAI::SynchronizePursuitSpeech);
