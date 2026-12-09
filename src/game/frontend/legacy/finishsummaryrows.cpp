#include "core/original.h"
#include "core/hook.h"
#include "game/frontend/screens/photofinishscreen.h"

namespace nfs::frontend {
void NFS_THISCALL PhotoFinishScreen_Setup(void* self) {
    static_cast<PhotoFinishScreen*>(self)->PublishSummary();
}
}
NFS_BIND_CODE(0x005a2ad0, nfs::frontend::PhotoFinishScreen_Setup);
NFS_DIAGNOSTIC_CODE(0x005a2ad0, nfs::frontend::PhotoFinishScreen_Setup);
