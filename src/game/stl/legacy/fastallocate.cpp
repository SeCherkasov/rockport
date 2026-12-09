#include "core/hook.h"
#include "game/stl/original_data/low_rdata.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
}  // namespace nfs::memory



// STL allocators that take their blocks from gFastMem (0x00925B30) under the
// name "STL" (0x00890F10).

namespace nfs::stl {

// 0x00453160, 29 bytes. allocate(n) for 36-byte elements: n * 36 bytes from
// gFastMem through FastMem_Alloc (0x005D29D0, thiscall, ret 8), whose
// answer is returned. Dead in the retail build. stdcall, one stack word,
// `ret 4`.

void* NFS_STDCALL Allocate36_453160(unsigned count) {
    return ::nfs::memory::FastMemAlloc(
        ::nfs::memory::kFastMem, count * 36u,
        reinterpret_cast<const char*>(NFS_AT(stlPoolTag)));
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x00453160, nfs::stl::Allocate36_453160);
NFS_DIAGNOSTIC_CODE(0x00453160, nfs::stl::Allocate36_453160);
