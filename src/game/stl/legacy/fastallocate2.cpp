#include "core/hook.h"
#include "game/stl/original_data/low_rdata.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
}  // namespace nfs::memory



// An array allocation out of gFastMem (0x00925B30). Belongs next to
// stl/fastallocate.cpp.

namespace nfs::stl {

// 0x005D29D0 -- FastMem_Alloc: thiscall on gFastMem, two words (size and
// name), `ret 0x8`, answers the block.

// 0x006CC700, 29 bytes. `count` records of 0x28 bytes (`lea eax,[eax+eax*4];
// shl eax,3`) from gFastMem under the name at 0x00890F10; the block stays
// in eax. ecx is not read: stdcall, one word, `ret 0x4`.
void* NFS_STDCALL AllocateRecords_6cc700(unsigned count) {
    return ::nfs::memory::FastMemAlloc(
        ::nfs::memory::kFastMem, count * 0x28u,
        reinterpret_cast<const char*>(NFS_AT(stlPoolTag)));
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x006cc700, nfs::stl::AllocateRecords_6cc700);
NFS_DIAGNOSTIC_CODE(0x006cc700, nfs::stl::AllocateRecords_6cc700);
