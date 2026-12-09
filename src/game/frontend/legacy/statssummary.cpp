#include "core/original.h"
#include "core/hook.h"
#include "game/frontend/screens/main_menu_screen.h"

namespace nfs::frontend {
void NFS_THISCALL UIMain_UpdateProfileData(void* self) {
    static_cast<MainMenuScreen*>(self)->RefreshProfile();
}
}
NFS_BIND_CODE(0x00528bc0, nfs::frontend::UIMain_UpdateProfileData);
NFS_DIAGNOSTIC_CODE(0x00528bc0, nfs::frontend::UIMain_UpdateProfileData);
