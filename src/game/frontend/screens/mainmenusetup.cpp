#include "core/original.h"
#include "core/hook.h"
#include "game/frontend/screens/main_menu_screen.h"

namespace nfs::frontend {
void NFS_THISCALL Setup_544e50(void* self) {
    static_cast<MainMenuScreen*>(self)->BuildOptions();
}
}
NFS_BIND_CODE(0x00544e50, nfs::frontend::Setup_544e50);
NFS_DIAGNOSTIC_CODE(0x00544e50, nfs::frontend::Setup_544e50);
