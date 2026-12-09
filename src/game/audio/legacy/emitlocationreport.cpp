#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/speech/pursuit_speech_catalog.h"
#include "game/audio/speech/scheduled_speech_event.h"
#include "game/audio/speech/speech_eventhistory.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/nis/eaxcop.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
bool MapIdToFlagBit_7018c0(int id, unsigned* word, unsigned* bit);
}  // namespace nfs::audio
namespace nfs::nis {
}  // namespace nfs::nis



// EmitLocationReport, zSpeech.obj.

namespace nfs::sweepK {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}


inline unsigned Sink(unsigned size, const void* record, unsigned descriptor,
                     unsigned tag, void* owner) {
    return reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        size, reinterpret_cast<const void*>(record),
        static_cast<unsigned>(descriptor), static_cast<unsigned>(tag), reinterpret_cast<void*>(owner)));
}

// The pursuit context, a pointer held at 0x00993CC8. Some of the originals
// test it for null before dereferencing it and some do not; the difference is
// kept as it stands, because a body that dereferences a null here is a body
// that only runs when the pointer is live.
inline unsigned char* Context() {
    return *reinterpret_cast<unsigned char**>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
}

// `mov eax,[ctx+0x54] / shr eax,0xb / test al,1`: bit eleven of the dword at
// +0x54, handed over as one or two.
inline unsigned Bit11(unsigned char* context) {
    return ((At<unsigned>(context, 0x54) >> 11) & 1u) + 1u;
}

// 0x007018C0 answers a word and a bit for an integer identifier. Its own
// definition -- audio/mapidtoflagbit.cpp, MapIdToFlagBit_7018c0 -- reads
// `bool(int, unsigned*, unsigned*)`, and the fields fed to it below are
// integers to the originals too: 0x007171F6 range-checks the very same +0x1A8
// with `jle` and `jge` before handing it over.
using DescribeFn = bool(int id, unsigned* word, unsigned* bit);

}  // namespace

// ---------------------------------------------------------------------------
// 0x00718390  "Setup_LocationReport". thiscall, bare `ret`. Six dwords.
//
// Everything is gated: a live context, a count at +0x1A8 in 1..0x50, a
// non-zero identifier at +0x1A4, and 0x007018C0 recognising the descriptor the
// count itself is. The two out-words go into the last two fields, and the
// fourth is a lookup of key 0x9E in the table whose object is the global
// 0x00992718, greater than one.
unsigned NFS_THISCALL EmitLocationReport_718390(void* self) {
    auto* const cop = static_cast<::nfs::nis::EAXCop*>(self);
    unsigned char* const context = Context();
    if (context == nullptr) {
        return 0;
    }
    const int count = At<int>(context, 0x1a8);
    if (count <= 0 || count >= 0x51) {
        return 0;
    }
    const unsigned who = At<unsigned>(context, 0x1a4);
    if (who == 0) {
        return 0;
    }

    unsigned record[6];
    record[2] = who;
    record[1] = Bit11(context);

    unsigned first = 0;
    unsigned second = 0;
    if (!::nfs::Named<DescribeFn>(&::nfs::audio::MapIdToFlagBit_7018c0)(count, &first, &second)) {
        return 0;
    }
    record[4] = first;
    record[5] = second;

    record[0] = cop->field_c;
    record[3] = ::nfs::audio::SharedSpeechHistory().UseCount(0x9e) > 1
                    ? 2u
                    : 1u;
    return Sink(0x18, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::Setup_LocationReport)), NFS_AT_INT(bss_0099258C), self);
}

}  // namespace nfs::sweepK

NFS_BIND_CODE(0x00718390, nfs::sweepK::EmitLocationReport_718390);
NFS_DIAGNOSTIC_CODE(0x00718390, nfs::sweepK::EmitLocationReport_718390);
