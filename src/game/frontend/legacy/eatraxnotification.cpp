#include "game/frontend/screens/uieatraxscreen.h"
#include "core/hook.h"

namespace nfs::frontend {
void NFS_THISCALL UIEATraxScreen_NotificationMessage(void* self, unsigned message,
    unsigned, unsigned, unsigned) {
    static_cast<UIEATraxScreen*>(self)->HandleMessage(message);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00550b80, nfs::frontend::UIEATraxScreen_NotificationMessage);
NFS_DIAGNOSTIC_CODE(0x00550b80, nfs::frontend::UIEATraxScreen_NotificationMessage);
