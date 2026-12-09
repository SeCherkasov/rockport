#include "core/hook.h"
#include "game/video/playback/movie_memory_hooks.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// More relays to the two free hooks: seven byte copies of the relay to the
// game's own hook at 0x008EE4D4 (memory/freehook.cpp), registered against
// Free_445280, and one relay to the hook of EA library unit 14 at
// 0x00909E58 (memory/freehook2.cpp), without the frame Free_7f78ae builds.

namespace nfs::memory {

// memory/freehook.cpp.
void Free_445280(void* block, unsigned bytes);

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using FreeHook516000Fn = void(void* block);

}  // namespace

// 0x00516000, 6 bytes. `jmp [0x00909E58]`: the stack goes through as is;
// the hook takes the block (the scalar deleting destructor in
// frontend/rows.cpp hands it one word). zFe.obj; its only reference is an
// EH funclet. Cdecl, the hook's own `ret`.
void Free_516000(void* block) {
    ::nfs::video::MovieReleaseHook<FreeHook516000Fn>()(block);
}

}  // namespace nfs::memory

NFS_BIND_CODE(0x00516000, nfs::memory::Free_516000);
NFS_DIAGNOSTIC_CODE(0x00516000, nfs::memory::Free_516000);
// Byte copies of 0x00445280 (`jmp [0x008EE4D4]`), none referenced.
NFS_BIND_CODE(0x0048d520, nfs::memory::Free_445280);
NFS_DIAGNOSTIC_CODE(0x0048d520, nfs::memory::Free_445280);
NFS_BIND_CODE(0x0048d700, nfs::memory::Free_445280);
NFS_DIAGNOSTIC_CODE(0x0048d700, nfs::memory::Free_445280);
NFS_BIND_CODE(0x0048e0d0, nfs::memory::Free_445280);
NFS_DIAGNOSTIC_CODE(0x0048e0d0, nfs::memory::Free_445280);
NFS_BIND_CODE(0x0048e100, nfs::memory::Free_445280);
NFS_DIAGNOSTIC_CODE(0x0048e100, nfs::memory::Free_445280);
NFS_BIND_CODE(0x0048e150, nfs::memory::Free_445280);
NFS_DIAGNOSTIC_CODE(0x0048e150, nfs::memory::Free_445280);
NFS_BIND_CODE(0x00491400, nfs::memory::Free_445280);
NFS_DIAGNOSTIC_CODE(0x00491400, nfs::memory::Free_445280);
NFS_BIND_CODE(0x00491470, nfs::memory::Free_445280);
NFS_DIAGNOSTIC_CODE(0x00491470, nfs::memory::Free_445280);
