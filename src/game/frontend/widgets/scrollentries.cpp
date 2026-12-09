#include "game/frontend/widgets/option_rows.h"
#include "core/hook.h"

namespace nfs::frontend {
// Native thiscall entry: no stack arguments and no result.
void NFS_THISCALL BuildScrollEntries_55c450(void* self) {
    OptionRows(self).BuildScrollEntries();
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0055c450, nfs::frontend::BuildScrollEntries_55c450);
NFS_DIAGNOSTIC_CODE(0x0055c450, nfs::frontend::BuildScrollEntries_55c450);
