#include "game/audio/speech/pursuit_speech_catalog.h"
#include "game/audio/speech/scheduled_speech_event.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::nis {
}  // namespace nfs::nis



// EmitDispPursuitUpdate, zSpeech.obj.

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

}  // namespace

// ---------------------------------------------------------------------------
// 0x00717140  "AnytimeEvents_DispPursuitUpdate". thiscall, `ret 0x4`; one
// caller, 0x0071C930. Three dwords and no test of the context at all.
unsigned NFS_THISCALL EmitDispPursuitUpdate_717140(void* self, void* unit) {
    unsigned record[3];
    record[0] = At<unsigned>(self, 0x0c);
    record[1] = VSlot<unsigned NFS_THISCALL(void*)>(unit, 0x34)(unit);
    record[2] = VSlot<unsigned NFS_THISCALL(void*)>(unit, 0x38)(unit);
    return Sink(0xc, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::AnytimeEvents_DispPursuitUpdate)), NFS_AT_INT(bss_0099257C), self);
}

}  // namespace nfs::sweepK

NFS_BIND_CODE(0x00717140, nfs::sweepK::EmitDispPursuitUpdate_717140);
NFS_DIAGNOSTIC_CODE(0x00717140, nfs::sweepK::EmitDispPursuitUpdate_717140);
