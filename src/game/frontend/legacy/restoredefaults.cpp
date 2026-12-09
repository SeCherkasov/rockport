#include "core/original.h"
#include "core/hook.h"
#include "game/frontend/screens/pc_controller_screen.h"
namespace nfs::frontend {
unsigned NFS_THISCALL RestoreDefaults_51d6e0(void* self) {
    return static_cast<PCControllerScreen*>(self)->RestoreDefaults();
}
}
NFS_BIND_CODE(0x0051d6e0, nfs::frontend::RestoreDefaults_51d6e0);
NFS_DIAGNOSTIC_CODE(0x0051d6e0, nfs::frontend::RestoreDefaults_51d6e0);
