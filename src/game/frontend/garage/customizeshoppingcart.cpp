#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"

// CustomizeShoppingCart, unassigned_03.obj.

namespace nfs::frontend {
// 0x007A6120. Whether the code stands among four. The original answers in `al`
// alone and snaps the stack itself.
bool NFS_STDCALL CustomizeShoppingCart_IsSlotIDNumberDecal(unsigned code) {
    return code == 0x71u || code == 0x72u || code == 0x69u || code == 0x6au;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a6120, nfs::frontend::CustomizeShoppingCart_IsSlotIDNumberDecal);
NFS_DIAGNOSTIC_CODE(0x007a6120, nfs::frontend::CustomizeShoppingCart_IsSlotIDNumberDecal);
