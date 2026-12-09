#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/speech/pursuit_speech_catalog.h"
#include "game/audio/speech/scheduled_speech_event.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::nis {
}  // namespace nfs::nis



// EmitDispBackupReply, zSpeech.obj.

namespace nfs::sweepK {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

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

// The pursuit context, a pointer held at 0x00993CC8. Some of the originals
// test it for null before dereferencing it and some do not; the difference is
// kept as it stands, because a body that dereferences a null here is a body
// that only runs when the pointer is live.
inline unsigned char* Context() {
    return *reinterpret_cast<unsigned char**>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00717090  "Backup_DispBackupReply". thiscall, `ret 0xC`, three stack
// arguments; one caller, 0x0071E480. Six dwords, the fourth of them a bare
// constant. The second argument is only ever tested against zero (`sete`), and
// the record's fifth field is the third argument passed straight through.
unsigned NFS_THISCALL EmitDispBackupReply_717090(void* self, void* unit,
                                                 unsigned present,
                                                 unsigned extra) {
    if (Context() == nullptr) {
        return 0;
    }
    unsigned record[6];
    record[0] = At<unsigned>(self, 0x0c);
    record[1] = present == 0 ? 2u : 1u;
    record[4] = 2;
    record[2] = VSlot<unsigned NFS_THISCALL(void*)>(unit, 0x34)(unit);
    record[3] = VSlot<unsigned NFS_THISCALL(void*)>(unit, 0x38)(unit);
    record[5] = extra;
    return Sink(0x18, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::Backup_DispBackupReply)), NFS_AT_INT(bss_009926B0), self);
}

}  // namespace nfs::sweepK

NFS_BIND_CODE(0x00717090, nfs::sweepK::EmitDispBackupReply_717090);
NFS_DIAGNOSTIC_CODE(0x00717090, nfs::sweepK::EmitDispBackupReply_717090);
