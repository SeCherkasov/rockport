#include "game/audio/speech/pursuit_speech_catalog.h"
#include "game/audio/speech/scheduled_speech_event.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

namespace nfs::sweep28 {
bool DecodeRange_701540(int value, unsigned* out);;
using DecodeRange_701540Fn = bool(int value, unsigned* out);;
}  // namespace nfs::sweep28

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep28 {
}  // namespace nfs::sweep28



// MiscSpeech_SMSCellCall, zSpeech.obj.

namespace nfs::sweepK {
namespace {

inline unsigned Sink(unsigned size, const void* record, unsigned descriptor,
                     unsigned tag, void* owner) {
    return reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        size, reinterpret_cast<const void*>(record),
        static_cast<unsigned>(descriptor), static_cast<unsigned>(tag), reinterpret_cast<void*>(owner)));
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x0071D860  "CellCall". cdecl, bare `ret`, one stack argument; two callers,
// 0x00531D40 and 0x0062B180. Two dwords out of 0x00701540 -- ours,
// audio/decoderange.cpp -- and nothing at all when that one refuses. The owner
// argument is a null here, not a `this`.
unsigned MiscSpeech_SMSCellCall(int value) {
        unsigned record[2];
    if (::nfs::Named<::nfs::sweep28::DecodeRange_701540Fn>(&::nfs::sweep28::DecodeRange_701540)(value, record) == 0) {
        return 0;
    }
    return Sink(0x8, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::CellCall)), NFS_AT_INT(bss_0099262C), nullptr);
}

}  // namespace nfs::sweepK

NFS_BIND_CODE(0x0071d860, nfs::sweepK::MiscSpeech_SMSCellCall);
NFS_DIAGNOSTIC_CODE(0x0071d860, nfs::sweepK::MiscSpeech_SMSCellCall);
