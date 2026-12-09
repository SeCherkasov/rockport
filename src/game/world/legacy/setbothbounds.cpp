#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
}  // namespace nfs::world



// SetBothBounds, zWorld2.obj.

namespace nfs::world {
// 0x00773AC0, 39 bytes. Sets both bounds of the navigator to the same
// position on a link (WRoadNav::SetBoundPos 0x0076F4A0, thiscall on this,
// `ret 0xC`), side 0 then side 1; the float travels as a raw word.
// thiscall, `ret 0x8`.
using Bounds773ac0SetFn = void NFS_THISCALL(void* self, void* link,
                                            unsigned position,
                                            unsigned side);

void NFS_THISCALL SetBothBounds_773ac0(void* self, void* link,
                                       unsigned position) {
    ::nfs::CodeAt<Bounds773ac0SetFn>(0x0076f4a0u)(self, link, position, 0);
    ::nfs::CodeAt<Bounds773ac0SetFn>(0x0076f4a0u)(self, link, position, 1);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00773ac0, nfs::world::SetBothBounds_773ac0);
NFS_DIAGNOSTIC_CODE(0x00773ac0, nfs::world::SetBothBounds_773ac0);
