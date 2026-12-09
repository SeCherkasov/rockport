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



// EmitRBReminder, zSpeech.obj.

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
// 0x00719750  "StaticRoadblock_RBReminder". thiscall, bare `ret`, slot 217.
// Two dwords and no test of anything.
unsigned NFS_THISCALL EmitRBReminder_719750(void* self) {
    auto* const cop = static_cast<::nfs::nis::EAXCop*>(self);
    unsigned record[2];
    record[0] = cop->field_c;
    record[1] = VSlot<unsigned NFS_THISCALL(void*)>(self, 0x78)(self);
    return Sink(0x8, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::StaticRoadblock_RBReminder)), NFS_AT_INT(bss_00992554), self);
}

}  // namespace nfs::sweepK

NFS_BIND_CODE(0x00719750, nfs::sweepK::EmitRBReminder_719750);
NFS_DIAGNOSTIC_CODE(0x00719750, nfs::sweepK::EmitRBReminder_719750);
