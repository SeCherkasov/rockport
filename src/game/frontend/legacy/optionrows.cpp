#include "game/frontend/widgets/option_rows.h"
#include "core/hook.h"

namespace nfs::frontend {
// Native thiscall entry: no stack arguments and no result.
void NFS_THISCALL BuildOptionRows_5577d0(void* self) {
    OptionRows(self).BuildMenuRows();
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005577d0, nfs::frontend::BuildOptionRows_5577d0);
NFS_DIAGNOSTIC_CODE(0x005577d0, nfs::frontend::BuildOptionRows_5577d0);
