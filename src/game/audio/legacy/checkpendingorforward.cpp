#include "game/audio/speech/current_sound_ai.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void NFS_THISCALL Refresh_71e8a0(void* self);
}  // namespace nfs::audio



// CheckPendingOrForward, zSpeech.obj.

namespace nfs::sweep03 {

namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) + offset);
}
}  // namespace

// 0x00720090
void NFS_THISCALL CheckPendingOrForward(void* self) {
    void* g = *reinterpret_cast<void**>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (At<unsigned>(g, 0x1D4) != 0) {
        return;
    }
    ::nfs::Named<void NFS_THISCALL(void*)>(&::nfs::audio::Refresh_71e8a0)(self);
}

}  // namespace nfs::sweep03

NFS_BIND_CODE(0x00720090, nfs::sweep03::CheckPendingOrForward);
NFS_DIAGNOSTIC_CODE(0x00720090, nfs::sweep03::CheckPendingOrForward);
