#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/speech/pursuit_speech_receivers.h"
#include "game/audio/speech/scheduled_speech_event.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/nis/eaxcop.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void ReleaseVectorTable_70e570();
}  // namespace nfs::audio
namespace nfs::nis {
}  // namespace nfs::nis



// EmitCollisionWorld, zSpeech.obj.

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
// 0x007192E0  "AnytimeEvents_CollisionWorld". thiscall, bare `ret`, slot 258
// of 0x008B1D98. Three dwords, the middle one always 0x20.
//
// Two calls come first and happen whatever else does: slot +0x48 of the object
// at 0x00992230 when that is live, and 0x0070E570 -- ours,
// audio/releasevectortable.cpp, cdecl with no arguments. The context is read
// without a null test afterwards.
unsigned NFS_THISCALL EmitCollisionWorld_7192e0(void* self) {
    auto* const cop = static_cast<::nfs::nis::EAXCop*>(self);
    void* const listener = *reinterpret_cast<void**>(NFS_AT(bss_00992230));
    if (listener != nullptr) {
        VSlot<void NFS_THISCALL(void*)>(listener, 0x48)(listener);
    }
    ::nfs::Named<void()>(&::nfs::audio::ReleaseVectorTable_70e570)();

    unsigned char* const context = Context();
    unsigned record[3];
    record[0] = cop->field_c;
    record[1] = 0x20;
    record[2] = 1;
    if (At<void*>(context, 0x130) != nullptr &&
        At<short>(context, 0x148) > 1) {
        record[2] = 2;
    }
    return Sink(0xc, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::AnytimeEvents_CollisionWorld)), static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::AnytimeEvents_CollisionWorld>()), self);
}

}  // namespace nfs::sweepK

NFS_BIND_CODE(0x007192e0, nfs::sweepK::EmitCollisionWorld_7192e0);
NFS_DIAGNOSTIC_CODE(0x007192e0, nfs::sweepK::EmitCollisionWorld_7192e0);
