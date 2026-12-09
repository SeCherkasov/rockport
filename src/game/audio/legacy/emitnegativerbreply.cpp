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



// EmitNegativeRBReply, zSpeech.obj.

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
// 0x00719790  "StaticRoadblock_NegativeRBReply". thiscall, bare `ret`, slot
// 218. One dword, and only when slot +0x1A0 of the object answers false.
unsigned NFS_THISCALL EmitNegativeRBReply_719790(void* self) {
    auto* const cop = static_cast<::nfs::nis::EAXCop*>(self);
    if (VSlot<unsigned char NFS_THISCALL(void*)>(self, 0x1a0)(self) != 0) {
        return 0;
    }
    unsigned record[1];
    record[0] = cop->field_c;
    return Sink(0x4, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::StaticRoadblock_NegativeRBReply)), NFS_AT_INT(bss_00992344), self);
}

}  // namespace nfs::sweepK

NFS_BIND_CODE(0x00719790, nfs::sweepK::EmitNegativeRBReply_719790);
NFS_DIAGNOSTIC_CODE(0x00719790, nfs::sweepK::EmitNegativeRBReply_719790);
