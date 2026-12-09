#include "game/frontend/widgets/slider_row_list.h"
#include "core/hook.h"

namespace nfs::frontend {
unsigned char NFS_THISCALL Scrollerina_Scroll(void* self, int direction) {
    return static_cast<SliderRowList*>(self)->Scroll(direction);
}
unsigned char NFS_THISCALL Scrollerina_ScrollWrapped(void* self, int direction) {
    return static_cast<SliderRowList*>(self)->ScrollWrapped(direction);
}
}
NFS_BIND_CODE(0x005a5020, nfs::frontend::Scrollerina_Scroll);
NFS_DIAGNOSTIC_CODE(0x005a5020, nfs::frontend::Scrollerina_Scroll);
NFS_BIND_CODE(0x005a51a0, nfs::frontend::Scrollerina_ScrollWrapped);
NFS_DIAGNOSTIC_CODE(0x005a51a0, nfs::frontend::Scrollerina_ScrollWrapped);
