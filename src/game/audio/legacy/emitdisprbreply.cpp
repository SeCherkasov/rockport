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



// EmitDispRBReply, zSpeech.obj.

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
// 0x00717740  "StaticRoadblock_DispRBReply". thiscall, `ret 0xC`; one caller,
// 0x0071AFF0. Six dwords.
//
// The third field is the third argument when it is not zero, else two when bit
// two of the context's +0x54 is set, else the same `<= 1 ? 1 : 8` on the signed
// byte at +0x15C that 0x007176D0 uses. The context is read without a null test.
unsigned NFS_THISCALL EmitDispRBReply_717740(void* self, void* unit,
                                             signed char busy,
                                             unsigned given) {
    unsigned char* const context = Context();
    unsigned record[6];
    record[0] = At<unsigned>(self, 0x0c);
    record[1] = VSlot<unsigned NFS_THISCALL(void*)>(self, 0x78)(self);
    if (given != 0) {
        record[2] = given;
    } else if (((At<unsigned>(context, 0x54) >> 2) & 1u) != 0) {
        record[2] = 2;
    } else {
        record[2] = At<signed char>(context, 0x15c) <= 1 ? 1u : 8u;
    }
    record[3] = busy <= 0 ? 2u : 1u;
    record[4] = VSlot<unsigned NFS_THISCALL(void*)>(unit, 0x34)(unit);
    record[5] = VSlot<unsigned NFS_THISCALL(void*)>(unit, 0x38)(unit);
    return Sink(0x18, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::StaticRoadblock_DispRBReply)), NFS_AT_INT(bss_0099265C), self);
}

}  // namespace nfs::sweepK

NFS_BIND_CODE(0x00717740, nfs::sweepK::EmitDispRBReply_717740);
NFS_DIAGNOSTIC_CODE(0x00717740, nfs::sweepK::EmitDispRBReply_717740);
