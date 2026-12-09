#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/screens/edit_game_details.h"

namespace nfs::frontend {
void NFS_THISCALL StepSelectedRow_556910(void* self, int forward) {
    static_cast<EditGameDetails*>(self)->StepSelectedOption(forward);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00556910, nfs::frontend::StepSelectedRow_556910);
NFS_DIAGNOSTIC_CODE(0x00556910, nfs::frontend::StepSelectedRow_556910);
