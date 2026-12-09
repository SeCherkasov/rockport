#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/screens/online_race_menu.h"

namespace nfs::frontend {
void NFS_THISCALL AttachScreenNotifiers_53cfe0(void* self) {
    static_cast<OnlineRaceMenu*>(self)->SetupNotifications();
}
}
NFS_BIND_CODE(0x0053cfe0, nfs::frontend::AttachScreenNotifiers_53cfe0);
NFS_DIAGNOSTIC_CODE(0x0053cfe0, nfs::frontend::AttachScreenNotifiers_53cfe0);
