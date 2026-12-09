#include "game/audio/speech/pursuit_speech_catalog.h"
#include "game/audio/speech/scheduled_speech_event.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/nis/eaxcop.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::nis {
}  // namespace nfs::nis



// EmitSpotted, zSpeech.obj.

namespace nfs::sweepK {
namespace {

// `mov eax,[obj] / call [eax+N]` with the object left in ecx: a real vtable,
// two dereferences deep, so the object goes in ecx and the slot is thiscall.
template <class Fn>
inline Fn* VSlot(void* object, unsigned offset) {
    unsigned char* const table = *reinterpret_cast<unsigned char**>(object);
    return *reinterpret_cast<Fn**>(table + offset);
}


inline unsigned Sink(unsigned size, const void* record, unsigned descriptor,
                     unsigned tag, void* owner) {
    return reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        size, reinterpret_cast<const void*>(record),
        static_cast<unsigned>(descriptor), static_cast<unsigned>(tag), reinterpret_cast<void*>(owner)));
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x007199D0  "AnytimeEvents_Spotted". thiscall, bare `ret`, slot 210. Two
// dwords, the second decided by slot +0x68 of the object against 80.
//
// The slot leaves its answer in st(0) unrounded and the original compares it
// there, so it is declared `long double`. `test ah,0x41 / je` keeps the two
// only when the answer is strictly greater; a NaN falls to the one, and so
// does `> 80.0f` in C++.
unsigned NFS_THISCALL EmitSpotted_7199d0(void* self) {
    auto* const cop = static_cast<::nfs::nis::EAXCop*>(self);
    unsigned record[2];
    record[0] = cop->field_c;
    const long double distance =
        VSlot<long double NFS_THISCALL(void*)>(self, 0x68)(self);
    record[1] = distance > 80.0f ? 2u : 1u;
    return Sink(0x8, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::AnytimeEvents_Spotted)), NFS_AT_INT(bss_00992524), self);
}

}  // namespace nfs::sweepK

NFS_BIND_CODE(0x007199d0, nfs::sweepK::EmitSpotted_7199d0);
NFS_DIAGNOSTIC_CODE(0x007199d0, nfs::sweepK::EmitSpotted_7199d0);
