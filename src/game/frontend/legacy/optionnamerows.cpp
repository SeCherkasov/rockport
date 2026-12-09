#include "game/frontend/widgets/option_rows.h"
#include "core/hook.h"

namespace nfs::frontend {
// Native thiscall entry: no stack arguments and no result.
void NFS_THISCALL BuildOptionNameRows_5345d0(void* self) {
    OptionRows(self).BuildNamedRows();
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005345d0, nfs::frontend::BuildOptionNameRows_5345d0);
NFS_DIAGNOSTIC_CODE(0x005345d0, nfs::frontend::BuildOptionNameRows_5345d0);
