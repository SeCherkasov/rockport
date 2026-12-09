#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/screens/messenger_overlay_screen.h"

namespace nfs::frontend {
void NFS_THISCALL AttachScreenNotifiers_53a700(void* self) {
    static_cast<MessengerOverlayScreen*>(self)->SetupNotifications();
}
}
NFS_BIND_CODE(0x0053a700, nfs::frontend::AttachScreenNotifiers_53a700);
NFS_DIAGNOSTIC_CODE(0x0053a700, nfs::frontend::AttachScreenNotifiers_53a700);
