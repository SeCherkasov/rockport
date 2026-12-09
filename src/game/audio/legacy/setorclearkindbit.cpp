#include "game/audio/speech/current_sound_ai.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// SetOrClearKindBit, zSpeech.obj.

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

// ---------------------------------------------------------------------------
// Set-or-clear-bit-2, then notify through a virtual slot when a global
// pending flag is clear.

template <bool Set>
void NFS_THISCALL SetOrClearKindBit(void* self, void* arg) {
    At<unsigned>(self, 0x30) = At<unsigned>(arg, 0x10);
    unsigned flags = At<unsigned>(self, 0x10);
    At<unsigned>(self, 0x10) = Set ? (flags | 2u) : (flags & ~2u);

    unsigned char* g = *reinterpret_cast<unsigned char**>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (*reinterpret_cast<unsigned*>(g + 0x1D4) == 0 &&
        *reinterpret_cast<unsigned*>(g + 0x138) == 2) {
        void** vtable = *reinterpret_cast<void***>(self);
        using Slot3 = void (NFS_THISCALL*)(void*, unsigned);
        reinterpret_cast<Slot3>(vtable[3])(self, 4u);
    }
}

}  // namespace nfs::sweep03

NFS_BIND_CODE(0x00704900, nfs::sweep03::SetOrClearKindBit<true>);
NFS_DIAGNOSTIC_CODE(0x00704900, nfs::sweep03::SetOrClearKindBit<true>);
NFS_BIND_CODE(0x007048c0, nfs::sweep03::SetOrClearKindBit<false>);
NFS_DIAGNOSTIC_CODE(0x007048c0, nfs::sweep03::SetOrClearKindBit<false>);
