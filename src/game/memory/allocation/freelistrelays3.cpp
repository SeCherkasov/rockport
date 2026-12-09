#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
unsigned UsedBytes_4a05f0();
}  // namespace nfs::memory



// One more unreferenced relay into the freelist allocator kept at
// 0x009117F4. Belongs next to memory/freelistrelays.cpp.

namespace nfs::memory {

// 0x004A05F0 -- UsedBytes_4a05f0 (memory/freelistrelays.cpp): slot 0x0C of
// the freelist (0x0049CF10, thiscall, `ret`), cdecl, no words, the answer
// in eax.
using Used4462c0Fn = unsigned();

// 0x004462C0, 5 bytes. `jmp 0x004A05F0`: a bare jump onto the relay above,
// the stack and the answer passing through. Cdecl, no words.
unsigned UsedBytes_4462c0() {
    return ::nfs::Named<Used4462c0Fn>(&::nfs::memory::UsedBytes_4a05f0)();
}

}  // namespace nfs::memory

NFS_BIND_CODE(0x004462c0, nfs::memory::UsedBytes_4462c0);
NFS_DIAGNOSTIC_CODE(0x004462c0, nfs::memory::UsedBytes_4462c0);
