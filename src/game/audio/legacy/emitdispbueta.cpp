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



// EmitDispBUETA, zSpeech.obj.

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
// 0x00717860  "Backup_DispBUETA". thiscall, bare `ret`. Two dwords: the
// object's own word and one bit standing for a speed bracket.
//
// The brackets are 10, 20, 40, 75, 100 and 140, and the value comes from slot
// +0x120 of the object at +0x130 of the context -- as a float left in st(0),
// which is why the slot is declared `long double`.
//
// The original stores it with `fst` at 0x00717890, not `fstp`: the wide value
// stays on the register stack and the *first* comparison, against 10, is made
// against the wide one, while every comparison after it reloads the rounded
// slot. That is the shape docs/RULES.md writes up, and `volatile float` is the
// only thing that makes GCC round where the original rounds.
//
// The polarities need no unpicking: `test ah,0x41 / jne` falls through exactly
// when the left side is strictly greater, and `test ah,0x5 / jp` falls through
// exactly when it is strictly less. A NaN takes neither, which is what `>` and
// `<` do in C++, so the chain is written plainly.
unsigned NFS_THISCALL EmitDispBUETA_717860(void* self) {
    unsigned char* const context = Context();
    if (context == nullptr) {
        return 0;
    }
    void* const source = At<void*>(context, 0x130);
    if (source == nullptr) {
        return 0;
    }

    unsigned record[2];
    record[0] = At<unsigned>(self, 0x0c);

    const long double wide =
        VSlot<long double NFS_THISCALL(void*)>(source, 0x120)(source);
    volatile float slot = static_cast<float>(wide);
    const float value = slot;

    if (wide > 10.0f && value < 20.0f) {
        record[1] = 1;
    } else if (value > 20.0f && value < 40.0f) {
        record[1] = 2;
    } else if (value > 40.0f && value < 75.0f) {
        record[1] = 4;
    } else if (value > 75.0f && value < 100.0f) {
        record[1] = 8;
    } else if (value > 100.0f && value < 140.0f) {
        record[1] = 0x10;
    } else if (value > 140.0f) {
        record[1] = 0x20;
    } else {
        return 0;
    }
    return Sink(0x8, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::Backup_DispBUETA)), NFS_AT_INT(bss_00992464), self);
}

}  // namespace nfs::sweepK

NFS_BIND_CODE(0x00717860, nfs::sweepK::EmitDispBUETA_717860);
NFS_DIAGNOSTIC_CODE(0x00717860, nfs::sweepK::EmitDispBUETA_717860);
