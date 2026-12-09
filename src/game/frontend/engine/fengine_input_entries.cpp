#include "game/frontend/engine/fengine.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend {
void NFS_THISCALL SetNumJoyPads_5b7420(void* self, unsigned char count) {
    static_cast<FEngine*>(self)->SetJoyPadCount(count);
}

void NFS_THISCALL ResetInput_5bb720(void* self) {
    static_cast<FEngine*>(self)->ResetInput();
}

void NFS_THISCALL SetByteOnChain_5b07d0(void* self, unsigned char enabled) {
    static_cast<FEngine*>(self)->SetInputEnabled(enabled);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b7420, nfs::frontend::SetNumJoyPads_5b7420);
NFS_DIAGNOSTIC_CODE(0x005b7420, nfs::frontend::SetNumJoyPads_5b7420);
NFS_BIND_CODE(0x005bb720, nfs::frontend::ResetInput_5bb720);
NFS_DIAGNOSTIC_CODE(0x005bb720, nfs::frontend::ResetInput_5bb720);
NFS_BIND_CODE(0x005b07d0, nfs::frontend::SetByteOnChain_5b07d0);
NFS_DIAGNOSTIC_CODE(0x005b07d0, nfs::frontend::SetByteOnChain_5b07d0);
