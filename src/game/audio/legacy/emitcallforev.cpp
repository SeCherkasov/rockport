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



// EmitCallForEV, zSpeech.obj.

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
// 0x00718540  "AnytimeEvents_CallForEV". thiscall, `ret 0x4`, slot 193 of
// 0x008B1D98. Two dwords.
//
// Three gates on the context -- live, a zero word at +0x1D4, and +0x138 not
// one -- and then the second field: the argument when it is not zero, else
// four when slot +0x1A0 of the object answers true, else one when slot +0x98
// of the object at +0x130 of the context answers more than one. When it
// answers one or less nothing is reported at all.
unsigned NFS_THISCALL EmitCallForEV_718540(void* self, unsigned given) {
    auto* const cop = static_cast<::nfs::nis::EAXCop*>(self);
    unsigned char* const context = Context();
    if (context == nullptr || At<unsigned>(context, 0x1d4) != 0 ||
        At<int>(context, 0x138) == 1) {
        return 0;
    }

    unsigned reason;
    if (given != 0) {
        reason = given;
    } else if (VSlot<unsigned char NFS_THISCALL(void*)>(self, 0x1a0)(self) !=
               0) {
        reason = 4;
    } else {
        void* const owner = At<void*>(context, 0x130);
        if (VSlot<int NFS_THISCALL(void*)>(owner, 0x98)(owner) <= 1) {
            return 0;
        }
        reason = 1;
    }

    unsigned record[2];
    record[0] = cop->field_c;
    record[1] = reason;
    return Sink(0x8, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::AnytimeEvents_CallForEV)), NFS_AT_INT(bss_00992624), self);
}

}  // namespace nfs::sweepK

NFS_BIND_CODE(0x00718540, nfs::sweepK::EmitCallForEV_718540);
NFS_DIAGNOSTIC_CODE(0x00718540, nfs::sweepK::EmitCallForEV_718540);
