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
namespace nfs::audio {
void* NFS_THISCALL GetRoadblock_704e00(void* self);
}  // namespace nfs::audio
namespace nfs::nis {
}  // namespace nfs::nis



// EmitRBApproach, zSpeech.obj.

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

// The pursuit context, a pointer held at 0x00993CC8. Some of the originals
// test it for null before dereferencing it and some do not; the difference is
// kept as it stands, because a body that dereferences a null here is a body
// that only runs when the pointer is live.
inline unsigned char* Context() {
    return *reinterpret_cast<unsigned char**>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
}

// Four of the original's own, called by address because they are still its.
// 0x00704E00 takes `this` in ecx and ends on a bare `ret`; 0x004CB460 ends on
// `ret 0x4` and passes ecx through to 0x004CB3F0, which reads it as `this`, so
// the caller's `mov ecx,0x992718` is an argument and not a leftover;
// 0x00715B90 is thiscall with a bare `ret` and leaves its answer in st(0)
// unrounded, which is why it is declared `long double`.
inline void* Call_704e00(void* self) {
    return ::nfs::Named<void* NFS_THISCALL(void*)>(&::nfs::audio::GetRoadblock_704e00)(self);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x007197D0  "StaticRoadblock_RBApproach". thiscall, bare `ret`, slot 219.
// Two dwords. 0x00704E00 is the original's, thiscall on the context with a
// bare `ret`, and slot +0x48 of what it answers gives a signed word: greater
// than zero is two, anything else is one.
unsigned NFS_THISCALL EmitRBApproach_7197d0(void* self) {
    auto* const cop = static_cast<::nfs::nis::EAXCop*>(self);
    unsigned char* const context = Context();
    if (context == nullptr) {
        return 0;
    }
    void* const unit = Call_704e00(context);
    if (unit == nullptr) {
        return 0;
    }
    unsigned record[2];
    record[0] = cop->field_c;
    record[1] =
        VSlot<short NFS_THISCALL(void*)>(unit, 0x48)(unit) > 0 ? 2u : 1u;
    return Sink(0x8, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::StaticRoadblock_RBApproach)), NFS_AT_INT(bss_00993C60), self);
}

}  // namespace nfs::sweepK

NFS_BIND_CODE(0x007197d0, nfs::sweepK::EmitRBApproach_7197d0);
NFS_DIAGNOSTIC_CODE(0x007197d0, nfs::sweepK::EmitRBApproach_7197d0);
