#include "core/hook.h"
#include "core/original.h"

// A front for the sorted-key lookup 0x00680AF0 (stl/sortedmap.cpp) over
// the container at +0x0C. Belongs next to stl/sortedmap.cpp.

namespace nfs::stl {

// 0x00680AF0 -- SortedFindKey: thiscall on the container, one word (the
// key), `ret 0x4`, answers the entry.
using Find6812e0Fn = unsigned NFS_THISCALL(void* container, unsigned key);

// 0x006812E0, 20 bytes. Looks the key up in the container at +0x0C of
// `this` (the original parks the key in a slot it pushes and the callee's
// `ret 0x4` takes it off); the answer stays in eax. Thiscall, one word,
// `ret 0x4`.
unsigned NFS_THISCALL FindKey_6812e0(void* self, unsigned key) {
    return ::nfs::CodeAt<Find6812e0Fn>(0x00680af0u)(
        static_cast<unsigned char*>(self) + 0xc, key);
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x006812e0, nfs::stl::FindKey_6812e0);
NFS_DIAGNOSTIC_CODE(0x006812e0, nfs::stl::FindKey_6812e0);
