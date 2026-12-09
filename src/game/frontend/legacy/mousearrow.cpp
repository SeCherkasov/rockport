#include "core/original.h"
#include "core/hook.h"
#include "game/frontend/screens/edit_game_details.h"

namespace nfs::frontend {
int NFS_THISCALL TakeMouseArrow_53cbe0(void* self, unsigned code) {
    // Keep the physical native argument cell live across both arrow probes.
    return static_cast<EditGameDetails*>(self)->TakeMouseArrow(code);
}
}
NFS_BIND_CODE(0x0053cbe0, nfs::frontend::TakeMouseArrow_53cbe0);
NFS_DIAGNOSTIC_CODE(0x0053cbe0, nfs::frontend::TakeMouseArrow_53cbe0);
