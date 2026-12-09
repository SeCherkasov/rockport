#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/speech/pursuit_speech_catalog.h"
#include "game/audio/speech/scheduled_speech_event.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/nis/eaxcop.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::nis {
}  // namespace nfs::nis



// EmitInitialCallForBU, zSpeech.obj.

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
// 0x007185D0  "Setup_InitialCallForBU" and "..._MS". thiscall, bare `ret`,
// slot 167 of 0x008B1D98. One report or the other, never both, and the choice
// is bit eleven of the context's +0x54: set sends one dword under the _MS
// name, clear sends two under the plain one with slot +0x78 behind it.
unsigned NFS_THISCALL EmitInitialCallForBU_7185d0(void* self) {
    auto* const cop = static_cast<::nfs::nis::EAXCop*>(self);
    unsigned char* const context = Context();
    if (context == nullptr) {
        return 0;
    }
    if (((At<unsigned>(context, 0x54) >> 11) & 1u) != 0) {
        unsigned record[1];
        record[0] = cop->field_c;
        return Sink(0x4, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::Setup_InitialCallForBU_MS)), NFS_AT_INT(bss_00993CC0), self);
    }
    unsigned record[2];
    record[1] = VSlot<unsigned NFS_THISCALL(void*)>(self, 0x78)(self);
    record[0] = cop->field_c;
    return Sink(0x8, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::Setup_InitialCallForBU)), NFS_AT_INT(bss_0099233C), self);
}

}  // namespace nfs::sweepK

NFS_BIND_CODE(0x007185d0, nfs::sweepK::EmitInitialCallForBU_7185d0);
NFS_DIAGNOSTIC_CODE(0x007185d0, nfs::sweepK::EmitInitialCallForBU_7185d0);
