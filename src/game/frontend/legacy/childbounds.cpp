#include "game/frontend/widgets/slider_row_list.h"
#include "core/hook.h"

namespace nfs::frontend {
void NFS_THISCALL Scrollerina_FindSize(void* self) {
    static_cast<SliderRowList*>(self)->MeasureBounds();
}
}
NFS_BIND_CODE(0x00586dc0, nfs::frontend::Scrollerina_FindSize);
NFS_DIAGNOSTIC_CODE(0x00586dc0, nfs::frontend::Scrollerina_FindSize);
