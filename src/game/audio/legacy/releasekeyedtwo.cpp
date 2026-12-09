#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/speech/pursuit_speech_flow.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/legacy/class_008b1f28.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// ReleaseKeyedTwo, zSpeech.obj.

namespace nfs::sweepK {
namespace {

// `mov eax,[obj] / call [eax+N]` with the object left in ecx: a real vtable,
// two dereferences deep, so the object goes in ecx and the slot is thiscall.
template <class Fn>
inline Fn* VSlot(void* object, unsigned offset) {
    unsigned char* const table = *reinterpret_cast<unsigned char**>(object);
    return *reinterpret_cast<Fn**>(table + offset);
}

// The pursuit context, a pointer held at 0x00993CC8. Some of the originals
// test it for null before dereferencing it and some do not; the difference is
// kept as it stands, because a body that dereferences a null here is a body
// that only runs when the pointer is live.
inline unsigned char* Context() {
    return *reinterpret_cast<unsigned char**>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
}

}  // namespace

// 0x0071B170  Asks the pursuit context for whatever it holds under key two,
// releases it through slot +0x164, and clears bit 28 of the object's +0x24.
// thiscall, bare `ret`, no stack arguments; one caller, at 0x0071F479.
//
// 0x00715610 is the original's, thiscall on the context read straight out of
// 0x00993CC8 without a null test, one stack argument, `ret 0x4` at 0x0071580E.
// The release is a real vtable two dereferences deep --
// `mov edx,[eax]; mov ecx,eax; call [edx+0x164]` at 0x0071B184 -- so the entry
// goes in ecx. The mask is `and DWORD PTR [esi+0x24],0xefffffff` at
// 0x0071B18E, and it runs only on the path that had something to release.
unsigned NFS_THISCALL ReleaseKeyedTwo_71b170(void* self) {
    auto* const object = static_cast<::nfs::audio::Class_008B1F28*>(self);
    void* const entry = ::nfs::audio::PursuitSpeechFlow::SelectPursuer(Context(), 2);
    if (entry == nullptr) {
        return 0;
    }
    const unsigned answer =
        VSlot<unsigned NFS_THISCALL(void*)>(entry, 0x164)(entry);
    object->field_24 &= 0xefffffffu;
    return answer;
}

}  // namespace nfs::sweepK

NFS_BIND_CODE(0x0071b170, nfs::sweepK::ReleaseKeyedTwo_71b170);
NFS_DIAGNOSTIC_CODE(0x0071b170, nfs::sweepK::ReleaseKeyedTwo_71b170);
