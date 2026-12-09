#include "core/original.h"
#include "core/hook.h"
#include "game/frontend/screens/pc_controller_screen.h"
namespace nfs::frontend {
void NFS_THISCALL UIOptionsPCController_Setup(void* self) {
    static_cast<PCControllerScreen*>(self)->BuildBindingWidgets();
}
}
NFS_BIND_CODE(0x0052a7b0, nfs::frontend::UIOptionsPCController_Setup);
NFS_DIAGNOSTIC_CODE(0x0052a7b0, nfs::frontend::UIOptionsPCController_Setup);
