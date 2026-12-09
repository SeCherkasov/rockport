#include "core/hook.h"
#include "game/frontend/garage/carcustomizemanager.h"

namespace nfs::sweep37 {
unsigned NFS_THISCALL CustomizationHash_7b5ef0(void* self, int part, int index) {
    return static_cast<frontend::CarCustomizeManager*>(self)->PartCaptionHash(part, index);
}
}  // namespace nfs::sweep37
NFS_BIND_CODE(0x007b5ef0, nfs::sweep37::CustomizationHash_7b5ef0);
NFS_DIAGNOSTIC_CODE(0x007b5ef0, nfs::sweep37::CustomizationHash_7b5ef0);
