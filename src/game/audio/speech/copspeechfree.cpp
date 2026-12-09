#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
bool NFS_THISCALL IsCopSpeechBusy_4bac70(void* self);;
using IsCopSpeechBusy_4bac70Fn = bool NFS_THISCALL(void* self);;
}  // namespace nfs::audio

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// CopSpeechFree, zSpeech.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// Whether the cop channel of the speech manager at 0x00992230 is free: no
// manager is not, bit 3 of its +0x28 is, and otherwise the channel (+0x2C,
// its +0x04) is free unless busy (Speech::Manager::IsCopSpeechBusy,
// 0x004BAC70, thiscall). The original writes this out in each body.
inline bool CopChannelFree() {
    void* const manager = *reinterpret_cast<void* const*>(NFS_AT(bss_00992230));
    if (manager == nullptr) {
        return false;
    }
    if ((At<unsigned>(manager, 0x28) >> 3 & 1u) != 0u) {
        return true;
    }
    using BusyFn = unsigned char NFS_THISCALL(void* self);
    return ::nfs::Named<::nfs::audio::IsCopSpeechBusy_4bac70Fn>(&::nfs::audio::IsCopSpeechBusy_4bac70)(
               At<unsigned char*>(manager, 0x2c) + 0x4) == 0;
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x007040C0, 41 bytes. cdecl, bare `ret`. With no speech manager at
// 0x00992230 the answer is false; with bit 3 of its +0x28 it is true;
// otherwise it is true while the cop channel (+0x2C, its +0x04) is not busy
// (Speech::Manager::IsCopSpeechBusy, 0x004BAC70, thiscall).
bool CopSpeechFree_7040c0() {
    return CopChannelFree();
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x007040c0, nfs::audio::CopSpeechFree_7040c0);
NFS_DIAGNOSTIC_CODE(0x007040c0, nfs::audio::CopSpeechFree_7040c0);
