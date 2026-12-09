#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::straight {
void NFS_THISCALL ClearBlock_56a540(void* self);
}  // namespace nfs::straight



// zFe2.obj: a wrapper around 0x0056A540 (PursuitData::ClearData in the
// reference map; frontend/straight.cpp). Nothing in the image refers to
// the body below.

namespace nfs::frontend {

// 0x0056A540 (frontend/straight.cpp): thiscall, bare `ret`; it never
// touches edx, which is how the original carries this across the call.
using Clear57ae20Fn = void NFS_THISCALL(void* self);

// 0x0057AE20, 10 bytes. 0x0056A540 on this; answers this. Thiscall, `ret`.
void* NFS_THISCALL Clear_57ae20(void* self) {
    ::nfs::Named<Clear57ae20Fn>(&::nfs::straight::ClearBlock_56a540)(self);
    return self;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0057ae20, nfs::frontend::Clear_57ae20);
NFS_DIAGNOSTIC_CODE(0x0057ae20, nfs::frontend::Clear_57ae20);
