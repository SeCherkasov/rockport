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



// EmitBUArrives, zSpeech.obj.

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
// 0x007186E0  "Backup_BUArrives", slot 191, and
// 0x00718720  "Setup_PrimaryEngage", slot 204. thiscall, bare `ret`. Three
// dwords: the object's own word and slots +0x34 and +0x38 of the object
// itself.
namespace {
unsigned EmitOwnPair(void* self, unsigned descriptor, unsigned tag) {
    unsigned record[3];
    record[0] = static_cast<::nfs::nis::EAXCop*>(self)->field_c;
    record[1] = VSlot<unsigned NFS_THISCALL(void*)>(self, 0x34)(self);
    record[2] = VSlot<unsigned NFS_THISCALL(void*)>(self, 0x38)(self);
    return Sink(0xc, record, descriptor, tag, self);
}
}  // namespace

unsigned NFS_THISCALL EmitBUArrives_7186e0(void* self) {
    return EmitOwnPair(self, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::Backup_BUArrives)), NFS_AT_INT(bss_00993C78));
}

}  // namespace nfs::sweepK

NFS_BIND_CODE(0x007186e0, nfs::sweepK::EmitBUArrives_7186e0);
NFS_DIAGNOSTIC_CODE(0x007186e0, nfs::sweepK::EmitBUArrives_7186e0);
