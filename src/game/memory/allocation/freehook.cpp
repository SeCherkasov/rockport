#include "game/anim/resources/animation_library_allocators.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Relays to the free hook kept at 0x008EE4D4 (cdecl: block, bytes; the
// callers in audio/audiocontainers.cpp and audio/eaxsoundhelpers2.cpp pass
// those two words). Both are unreferenced; they sit in zAnim.obj and
// zDynamics.obj.

namespace nfs::memory {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using FreeHookFn = void(void* block, unsigned bytes);

}  // namespace

// 0x00445280, 6 bytes. `jmp [0x008EE4D4]`: the stack goes through as is.
// Cdecl, the hook's own `ret`.
void Free_445280(void* block, unsigned bytes) {
    ::nfs::anim::ReadAnimationReleaser<FreeHookFn>()(block, bytes);
}

// 0x0048D6D0, 6 bytes. The same relay again. Cdecl.
void Free_48d6d0(void* block, unsigned bytes) {
    ::nfs::anim::ReadAnimationReleaser<FreeHookFn>()(block, bytes);
}

}  // namespace nfs::memory

NFS_BIND_CODE(0x00445280, nfs::memory::Free_445280);
NFS_DIAGNOSTIC_CODE(0x00445280, nfs::memory::Free_445280);
NFS_BIND_CODE(0x0048d6d0, nfs::memory::Free_48d6d0);
NFS_DIAGNOSTIC_CODE(0x0048d6d0, nfs::memory::Free_48d6d0);
