#include "game/world/streaming/track_streamer_user_memory.h"
#include "game/world/roads/trackstreamer.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
void* HeapAlloc(unsigned size, unsigned flags);
}  // namespace nfs::memory



// The allocation behind a front-end shape: from the general heap while the
// word at 0x009AB208 is zero, otherwise carved from the arena at 0x009AA9D0
// under the name 'Unnamed shape mem' (0x0089B608). Placed by the string and
// by its neighbours (frontend/screens.cpp, frontend/notify.cpp); nothing in
// the image references it.

namespace nfs::frontend {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x00465A70, the heap allocation (memory/heap.cpp): cdecl, size and
// flags, block in eax.
using HeapAlloc5173c0Fn = void*(unsigned bytes, unsigned flags);
// 0x00723A00, the arena carve: thiscall on 0x009AA9D0, size, name and a
// zero word, `ret 0xc`, block in eax (audio/soundload.cpp).

}  // namespace

// 0x005173C0, 50 bytes. The zero pushed first serves both paths: the
// heap's flags and the arena's last word. Stdcall, one word, `ret 0x4`,
// the callee's block is the answer.
void* NFS_STDCALL AllocShapeMemory_5173c0(unsigned bytes) {
    if (Global<unsigned>(NFS_ADDR(::nfs::world::TrackStreamer::Current().field_838)) == 0u) {
        return ::nfs::Named<HeapAlloc5173c0Fn>(&::nfs::memory::HeapAlloc)(bytes, 0u);
    }
    return ::nfs::world::AllocateTrackUserMemory(
        &::nfs::world::TrackStreamer::Current(), bytes,
        reinterpret_cast<const char*>(NFS_AT(rdata_0089B608)), 0);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005173c0, nfs::frontend::AllocShapeMemory_5173c0);
NFS_DIAGNOSTIC_CODE(0x005173c0, nfs::frontend::AllocShapeMemory_5173c0);
