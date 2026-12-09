#include "core/original.h"
#include "core/hook.h"
#include "game/frontend/screens/pc_controller_screen.h"
namespace nfs::frontend {
void NFS_THISCALL UIOptionsPCController_NotificationMessage(void* self,
    unsigned message, unsigned second, unsigned third, unsigned fourth) {
    static_cast<PCControllerScreen*>(self)->HandleMessage(message, second, third, fourth);
}
}
NFS_BIND_CODE(0x00545f70, nfs::frontend::UIOptionsPCController_NotificationMessage);
NFS_DIAGNOSTIC_CODE(0x00545f70, nfs::frontend::UIOptionsPCController_NotificationMessage);

namespace nfs::frontend {

void NFS_THISCALL NotifyPCControllerFromInterface(void* face, unsigned message, unsigned second, unsigned third, unsigned fourth) {
    UIOptionsPCController_NotificationMessage(static_cast<char*>(face) - 0x2c, message, second, third, fourth);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0054fc70, nfs::frontend::NotifyPCControllerFromInterface);
NFS_DIAGNOSTIC_CODE(0x0054fc70, nfs::frontend::NotifyPCControllerFromInterface);
