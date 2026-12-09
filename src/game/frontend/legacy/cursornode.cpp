#include "core/hook.h"
#include "game/frontend/widgets/slider_row_list.h"

namespace nfs::frontend {
void NFS_THISCALL RetireNode_592750(void* self, void* datum) {
    static_cast<SliderRowList*>(self)->PrepareDatumRemoval(datum);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00592750, nfs::frontend::RetireNode_592750);
NFS_DIAGNOSTIC_CODE(0x00592750, nfs::frontend::RetireNode_592750);
