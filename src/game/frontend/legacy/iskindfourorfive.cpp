#include "core/hook.h"
#include "core/original.h"
#include "game/runtime/flow/manager.h"

// IsKindFourOrFive, zFe.obj.

namespace nfs::sweep14 {

// 0x0050DE50. True when the dword at +0x20 is 4 or 5.
bool NFS_THISCALL IsKindFourOrFive_50de50(void* self) {
    return static_cast<::nfs::game::GameFlowManager*>(self)->IsKindFourOrFive();
}

}  // namespace nfs::sweep14

NFS_BIND_CODE(0x0050de50, nfs::sweep14::IsKindFourOrFive_50de50);
NFS_DIAGNOSTIC_CODE(0x0050de50, nfs::sweep14::IsKindFourOrFive_50de50);
