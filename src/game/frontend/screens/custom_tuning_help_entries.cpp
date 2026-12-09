#include "game/frontend/screens/customtuningscreen.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend {

void NFS_THISCALL ShowHelpBlurb_5a61e0(void* self) {
    static_cast<CustomTuningScreen*>(self)->ShowHelpBlurb();
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005a61e0, nfs::frontend::ShowHelpBlurb_5a61e0);
NFS_DIAGNOSTIC_CODE(0x005a61e0, nfs::frontend::ShowHelpBlurb_5a61e0);
