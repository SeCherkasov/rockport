#include "core/field.h"
#include "game/video/playback/movie_memory_hooks.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// RCMP: the allocation helper GetFirstFrame (0x007F7FCD) calls with the
// size of its frame record, through the allocator hook the library keeps
// at 0x00909E54 (pool word at 0x00909E5C).

namespace nfs::video {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// The hook at 0x00909E54: cdecl, five stack words.
using Alloc7f7865Fn = void*(const char* tag, int size, int flags,
                            int alignment, int pool);

// 0x007F7865, 32 bytes (the database entry of 41 runs over the test of
// +0x18 at 0x007F7885). The hook gets the empty string 0x00890978, the
// size, two zeros and the pool word; its answer is the block. Cdecl, one
// stack word.
void* Allocate_7f7865(int size) {
    return ::nfs::video::MovieAllocationHook<Alloc7f7865Fn>()(
        reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)), size, 0, 0,
        static_cast<int>(::nfs::video::MovieMemoryHookState().context));
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007f7865, nfs::video::Allocate_7f7865);
NFS_DIAGNOSTIC_CODE(0x007f7865, nfs::video::Allocate_7f7865);
