#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
}  // namespace nfs::world



// SetBounds, zWorld2.obj.

namespace nfs::world {
// 0x0076FC50, 41 bytes. Sets both bounds of the navigator on a link
// (WRoadNav::SetBoundPos 0x0076F4A0, thiscall on this, `ret 0xC`): the
// third word for side 0, then the second for side 1. The float positions
// travel as raw words, as the original moves them. thiscall, `ret 0xC`.
using Bounds76fc50SetFn = void NFS_THISCALL(void* self, void* link,
                                            unsigned position,
                                            unsigned side);

void NFS_THISCALL SetBounds_76fc50(void* self, void* link, unsigned second,
                                   unsigned first) {
    ::nfs::CodeAt<Bounds76fc50SetFn>(0x0076f4a0u)(self, link, first, 0);
    ::nfs::CodeAt<Bounds76fc50SetFn>(0x0076f4a0u)(self, link, second, 1);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0076fc50, nfs::world::SetBounds_76fc50);
NFS_DIAGNOSTIC_CODE(0x0076fc50, nfs::world::SetBounds_76fc50);
