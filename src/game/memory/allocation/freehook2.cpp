#include "core/hook.h"
#include "game/video/playback/movie_memory_hooks.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Relays to the free hook of EA library unit 14 kept at 0x00909E58 (the
// scalar deleting destructor in frontend/rows.cpp hands it one word, the
// block). Placed next to memory/freehook.cpp, which holds the same kind of
// relay to the game's own hook.

namespace nfs::memory {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using FreeHook7f78aeFn = void(void* block);

}  // namespace

// 0x007F78AE, 10 bytes. A frame, then `jmp [0x00909E58]`: the stack goes
// through as is. No caller or reference in the image; unassigned_14.obj.
// Cdecl, the hook's own `ret`.
void Free_7f78ae(void* block) {
    ::nfs::video::MovieReleaseHook<FreeHook7f78aeFn>()(block);
}

}  // namespace nfs::memory

NFS_BIND_CODE(0x007f78ae, nfs::memory::Free_7f78ae);
NFS_DIAGNOSTIC_CODE(0x007f78ae, nfs::memory::Free_7f78ae);
