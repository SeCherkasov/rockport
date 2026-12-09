#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void ReleaseVectorTable_70e570();
}  // namespace nfs::audio



// EndPursuit, zSpeech.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

using PlainFn = void NFS_THISCALL(void* self);

}  // namespace

// 0x0071F6C0, 30 bytes. Reset the pursuit (SoundAI::ResetPursuit,
// 0x0071CB10, thiscall on the caller's ecx, `ret 0x4`, flag 1), call slot
// +0x48 of [0x00992230] when set (thiscall, no stack words) and clear the
// playback (0x0070E570, cdecl). The argument is not read. thiscall,
// `ret 0x4`.
using Reset71f6c0Fn = void NFS_THISCALL(void* self, int flag);
using Clear71f6c0Fn = void();

void NFS_THISCALL EndPursuit_71f6c0(void* self, unsigned unused) {
    static_cast<void>(unused);
    ::nfs::CodeAt<Reset71f6c0Fn>(0x0071cb10u)(self, 1);
    void* const speech = NFS_OBJ(bss_00992230);
    if (speech != nullptr) {
        Slot<PlainFn>(speech, 0x48)(speech);
    }
    ::nfs::Named<Clear71f6c0Fn>(&::nfs::audio::ReleaseVectorTable_70e570)();
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0071f6c0, nfs::audio::EndPursuit_71f6c0);
NFS_DIAGNOSTIC_CODE(0x0071f6c0, nfs::audio::EndPursuit_71f6c0);
