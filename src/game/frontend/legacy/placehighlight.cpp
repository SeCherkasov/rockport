#include "core/original.h"
#include "core/hook.h"
#include "game/frontend/screens/pc_controller_screen.h"
namespace nfs::frontend {
unsigned NFS_THISCALL PlaceHighlightNative_51d660(void* self) {
    return static_cast<PCControllerScreen*>(self)->HighlightSelection();
}
void NFS_THISCALL PlaceHighlight_51d660(void* self) {
    static_cast<PCControllerScreen*>(self)->HighlightSelection();
}
}
NFS_BIND_CODE(0x0051d660, nfs::frontend::PlaceHighlightNative_51d660);
NFS_DIAGNOSTIC_CODE(0x0051d660, nfs::frontend::PlaceHighlightNative_51d660);
