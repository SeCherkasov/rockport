#include "game/audio/speech/pursuit_speech_catalog.h"
#include "game/audio/speech/scheduled_speech_event.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/nis/eaxcop.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep03 {
unsigned NFS_STDCALL SmallEnumLookup(unsigned idx);
}  // namespace nfs::sweep03



// EmitBUReminder, zSpeech.obj.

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
// 0x00718640  "Backup_CallForBU", slot 168 of 0x008B1D98, and
// 0x00718690  "Backup_BUReminder", slot 190. thiscall, `ret 0x4`. Three
// dwords, the same three both times: the object's own word, slot +0x78, and
// 0x007005B0 -- ours, stdcall, `ret 0x4` -- on the argument.
namespace {
unsigned EmitBackupCall(void* self, unsigned kind, unsigned descriptor,
                        unsigned tag) {
    unsigned record[3];
    record[1] = VSlot<unsigned NFS_THISCALL(void*)>(self, 0x78)(self);
    record[2] = ::nfs::Named<unsigned NFS_STDCALL(unsigned)>(&::nfs::sweep03::SmallEnumLookup)(kind);
    record[0] = static_cast<::nfs::nis::EAXCop*>(self)->field_c;
    return Sink(0xc, record, descriptor, tag, self);
}
}  // namespace

unsigned NFS_THISCALL EmitBUReminder_718690(void* self, unsigned kind) {
    return EmitBackupCall(self, kind, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::Backup_BUReminder)), NFS_AT_INT(bss_009923E4));
}

}  // namespace nfs::sweepK

NFS_BIND_CODE(0x00718690, nfs::sweepK::EmitBUReminder_718690);
NFS_DIAGNOSTIC_CODE(0x00718690, nfs::sweepK::EmitBUReminder_718690);
