#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/speech/pursuit_speech_catalog.h"
#include "game/audio/speech/scheduled_speech_event.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
unsigned RandomBelow(unsigned bound);
}  // namespace nfs::math
namespace nfs::nis {
}  // namespace nfs::nis



// ReportRunRecord, zSpeech.obj.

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
// 0x00717420 -- hand the logger a four-word record describing where the run
// is and which of the three sources named it.
//
// thiscall, no stack arguments, bare `ret`. One caller, 0x0071F6E0.
//
// The session lives at 0x00993CC8 and holds three descriptors, tried in order
// -- +0x1C8, +0x1A8, +0x1B0 -- until 0x007018C0 (cdecl, the descriptor and two
// out-words, answers a byte) says it recognised one. Beside them lie three
// identifiers at +0x1C4, +0x1A4 and +0x1AC, tried in the same order; when all
// three are zero the record carries a bit picked at random out of the low four
// instead (0x0045DA30 answers a number below its argument).
//
// The two out-words are left uninitialised by the original when none of the
// three descriptors is recognised. They are cleared here, which is a value
// where the original had whatever the stack held.
void NFS_THISCALL ReportRunRecord_717420(void* self) {
    using DescribeFn = unsigned char(void* descriptor, unsigned* first,
                                     unsigned* second);
    using RandomFn = unsigned(unsigned limit);

    void* const session = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (session == nullptr) {
        return;
    }

    unsigned first = 0;
    unsigned second = 0;
    if (::nfs::CodeAt<DescribeFn>(0x007018c0u)(At<void*>(session, 0x1c8),
                                               &first, &second) == 0 &&
        ::nfs::CodeAt<DescribeFn>(0x007018c0u)(At<void*>(session, 0x1a8),
                                               &first, &second) == 0) {
        ::nfs::CodeAt<DescribeFn>(0x007018c0u)(At<void*>(session, 0x1b0), &first,
                                               &second);
    }

    unsigned which = At<unsigned>(session, 0x1c4);
    if (which == 0) {
        which = At<unsigned>(session, 0x1a4);
    }
    if (which == 0) {
        which = At<unsigned>(session, 0x1ac);
    }
    if (which == 0) {
        which = 1u << ::nfs::Named<RandomFn>(&::nfs::math::RandomBelow)(4);
    }

    unsigned record[4];
    record[0] = At<unsigned>(self, 0x0c);
    record[1] = first;
    record[2] = second;
    record[3] = which;

    reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        0x10, reinterpret_cast<const void*>(record),
        reinterpret_cast<unsigned>(reinterpret_cast<const void*>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::AnytimeEvents_DispBreakAway))), reinterpret_cast<unsigned>(reinterpret_cast<const void*>(NFS_AT(bss_0099264C))), reinterpret_cast<void*>(self)));
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00717420, nfs::audio::ReportRunRecord_717420);
NFS_DIAGNOSTIC_CODE(0x00717420, nfs::audio::ReportRunRecord_717420);
