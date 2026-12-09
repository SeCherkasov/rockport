#include "core/original.h"
#include "core/hook.h"
#include "game/frontend/screens/pc_controller_screen.h"
namespace nfs::frontend {
void NFS_THISCALL ToggleSection_52af70(void* self) {
    static_cast<PCControllerScreen*>(self)->ToggleBindingCapture();
}
}
NFS_BIND_CODE(0x0052af70, nfs::frontend::ToggleSection_52af70);
NFS_DIAGNOSTIC_CODE(0x0052af70, nfs::frontend::ToggleSection_52af70);
