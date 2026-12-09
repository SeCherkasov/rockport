#include "core/original.h"
#include "core/hook.h"
#include "game/frontend/screens/pause_menu_screen.h"

namespace nfs::sweep48 {
void* NFS_THISCALL ConstructScreen_54fe70(void* self, void* argument) {
    return static_cast<frontend::PauseMenuScreen*>(self)->Initialize(argument);
}
}
NFS_BIND_CODE(0x0054fe70, nfs::sweep48::ConstructScreen_54fe70);
NFS_DIAGNOSTIC_CODE(0x0054fe70, nfs::sweep48::ConstructScreen_54fe70);
