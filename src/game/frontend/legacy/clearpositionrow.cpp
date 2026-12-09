#include "core/original.h"
#include "core/hook.h"
#include "game/frontend/screens/edit_game_details.h"

namespace nfs::frontend {
void NFS_THISCALL ClearPositionRow_53c7d0(void* self) {
    static_cast<EditGameDetails*>(self)->PublishPositionSelection();
}
}
NFS_BIND_CODE(0x0053c7d0, nfs::frontend::ClearPositionRow_53c7d0);
NFS_DIAGNOSTIC_CODE(0x0053c7d0, nfs::frontend::ClearPositionRow_53c7d0);
