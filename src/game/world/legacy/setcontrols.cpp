#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void NFS_THISCALL WRoadNav_SetControlPos(void* self, void* record, unsigned char side);
}  // namespace nfs::math



// SetControls, zWorld2.obj.

namespace nfs::world {
// 0x0076F3B0, 31 bytes. The control position is set from the record for
// side 1, then side 0 (0x0076F140, thiscall, `ret 0x8`). thiscall,
// `ret 0x4`.
using Control76f3b0Fn = void NFS_THISCALL(void* self, void* record,
                                          unsigned char side);

void NFS_THISCALL SetControls_76f3b0(void* self, void* record) {
    ::nfs::Named<Control76f3b0Fn>(&::nfs::math::WRoadNav_SetControlPos)(self, record, 1);
    ::nfs::Named<Control76f3b0Fn>(&::nfs::math::WRoadNav_SetControlPos)(self, record, 0);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0076f3b0, nfs::world::SetControls_76f3b0);
NFS_DIAGNOSTIC_CODE(0x0076f3b0, nfs::world::SetControls_76f3b0);
