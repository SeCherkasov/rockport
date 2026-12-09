#include "core/original.h"
#include "core/hook.h"
#include "game/frontend/screens/pc_controller_screen.h"
namespace nfs::frontend {
int NFS_THISCALL RefreshRows_51d410(void* self) {
    return std::bit_cast<int>(static_cast<PCControllerScreen*>(self)->RefreshBindingRows());
}
}
NFS_BIND_CODE(0x0051d410, nfs::frontend::RefreshRows_51d410);
NFS_DIAGNOSTIC_CODE(0x0051d410, nfs::frontend::RefreshRows_51d410);
