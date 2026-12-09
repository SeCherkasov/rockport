#include "core/hook.h"
#include "game/frontend/widgets/slider_row_list.h"

namespace nfs::frontend {
unsigned char NFS_THISCALL MoveWindow_59b470(void* self, int steps) {
    return static_cast<SliderRowList*>(self)->MoveWindow(steps);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0059b470, nfs::frontend::MoveWindow_59b470);
NFS_DIAGNOSTIC_CODE(0x0059b470, nfs::frontend::MoveWindow_59b470);
