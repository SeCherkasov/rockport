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



// EmitDispRBUpdate, zSpeech.obj.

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
// 0x007176D0  "StaticRoadblock_DispRBUpdate". thiscall, `ret 0x8`; one caller,
// 0x0071EF50. Four dwords, and only the second of the two stack arguments is
// read -- as a byte, against zero, signed (`setle`).
//
// The context is dereferenced without a null test. The last field is
// `cmp cl,1 / setle / dec / and 7 / inc` on the signed byte at +0x15C, which
// is one when the byte is at most one and eight when it is not.
unsigned NFS_THISCALL EmitDispRBUpdate_7176d0(void* self, unsigned,
                                              signed char busy) {
    unsigned char* const context = Context();
    unsigned record[4];
    record[0] = At<unsigned>(self, 0x0c);
    record[1] = VSlot<unsigned NFS_THISCALL(void*)>(self, 0x78)(self);
    record[3] = At<signed char>(context, 0x15c) <= 1 ? 1u : 8u;
    record[2] = busy <= 0 ? 2u : 1u;
    return Sink(0x10, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::StaticRoadblock_DispRBUpdate)), NFS_AT_INT(bss_009926F4), self);
}

}  // namespace nfs::sweepK

NFS_BIND_CODE(0x007176d0, nfs::sweepK::EmitDispRBUpdate_7176d0);
NFS_DIAGNOSTIC_CODE(0x007176d0, nfs::sweepK::EmitDispRBUpdate_7176d0);
