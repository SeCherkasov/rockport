#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/screens/online_menu_factory.h"

namespace nfs::frontend {
void* CreateOnlineMenu_571bc0(void* setup) {
    return OnlineMenuFactory::Create(setup);
}
}
NFS_BIND_CODE(0x00571bc0, nfs::frontend::CreateOnlineMenu_571bc0);
NFS_DIAGNOSTIC_CODE(0x00571bc0, nfs::frontend::CreateOnlineMenu_571bc0);
