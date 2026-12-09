#include "core/hook.h"
#include "game/frontend/widgets/slider_row_list.h"

namespace nfs::frontend {
bool NFS_THISCALL Scrollerina_MoveSelected(void* self, int direction, unsigned full) {
    return static_cast<SliderRowList*>(self)->MoveSelectedDatum(direction, static_cast<unsigned char>(full)) != 0;
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005a5320, nfs::frontend::Scrollerina_MoveSelected);
NFS_DIAGNOSTIC_CODE(0x005a5320, nfs::frontend::Scrollerina_MoveSelected);
