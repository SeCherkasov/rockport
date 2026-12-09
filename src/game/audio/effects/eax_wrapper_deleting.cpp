#include "game/audio/effects/eaxsnd8wrapper.h"
#include "game/memory/allocation/heap.h"
#include "core/hook.h"

namespace nfs::audio {

void EAXSND8Wrapper::ReleaseOwned(EAXSND8Wrapper* self) {
    // Native tests held self only after testing the late flags byte.
    if (self != nullptr) ::nfs::memory::HeapFree(self);
}

EAXSND8Wrapper* EAXSND8Wrapper::Delete(
    EAXSND8Wrapper* self, const volatile unsigned& flags) {
    Destroy(self);
    // Read just the native low byte, after the complete owned destructor call.
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0) {
        ReleaseOwned(self);
    }
    return self;
}

// Native4BA650 whole34bytes: TC1, original S4 BYTE late, full held self, RET4.
// The ordinary formal is borrowed; its actual public S4 identity is an emitted gate.
EAXSND8Wrapper* NFS_THISCALL EAXSND8Wrapper::DeleteNative(EAXSND8Wrapper* self, unsigned flags) {
    return Delete(self, flags);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004ba650, nfs::audio::EAXSND8Wrapper::DeleteNative);
NFS_DIAGNOSTIC_CODE(0x004ba650, nfs::audio::EAXSND8Wrapper::DeleteNative);
