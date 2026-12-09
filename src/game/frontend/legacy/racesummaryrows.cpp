#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/screens/edit_game_details.h"

namespace nfs::frontend {
void NFS_THISCALL EditGameDetails_Setup(void* self) {
    static_cast<EditGameDetails*>(self)->SetupRows();
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0053aef0, nfs::frontend::EditGameDetails_Setup);
NFS_DIAGNOSTIC_CODE(0x0053aef0, nfs::frontend::EditGameDetails_Setup);
