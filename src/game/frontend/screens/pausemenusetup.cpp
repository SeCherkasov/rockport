#include "core/original.h"
#include "core/hook.h"
#include "game/frontend/screens/pause_menu_screen.h"

namespace nfs::frontend {
void NFS_THISCALL Setup_52b4d0(void* self) {
    static_cast<PauseMenuScreen*>(self)->BuildOptions();
}
}
NFS_BIND_CODE(0x0052b4d0, nfs::frontend::Setup_52b4d0);
NFS_DIAGNOSTIC_CODE(0x0052b4d0, nfs::frontend::Setup_52b4d0);
