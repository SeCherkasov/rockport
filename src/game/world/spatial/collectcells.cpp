#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
}  // namespace nfs::world



// CollectCells, zWorld2.obj.

namespace nfs::world {
// 0x00773850, 85 bytes. Gathers the cells of the box spanned by two
// four-word corners, copied into one eight-word frame block, into sink
// (0x007736E0, thiscall, `ret 0x8`). The body never touches ecx: the grid
// the caller left there goes straight on to 0x007736E0, so it is this.
// thiscall, `ret 0xc`.
using Cells773850CollectFn = void NFS_THISCALL(void* grid,
                                               const unsigned* corners,
                                               void* sink);

void NFS_THISCALL CollectCells_773850(void* self, const unsigned* low,
                                      const unsigned* high, void* sink) {
    unsigned corners[8];
    corners[0] = low[0];
    corners[1] = low[1];
    corners[2] = low[2];
    corners[3] = low[3];
    corners[4] = high[0];
    corners[5] = high[1];
    corners[6] = high[2];
    corners[7] = high[3];
    ::nfs::CodeAt<Cells773850CollectFn>(0x007736e0u)(self, corners, sink);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00773850, nfs::world::CollectCells_773850);
NFS_DIAGNOSTIC_CODE(0x00773850, nfs::world::CollectCells_773850);
