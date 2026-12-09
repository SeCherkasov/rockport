#include "game/frontend/widgets/option_scroll_screen.h"
#include "core/hook.h"

namespace nfs::frontend {
// 00554ad0: thiscall, no stack arguments, bare ret.
void NFS_THISCALL Refill_554ad0(void* self) {
    static_cast<OptionScrollScreen*>(self)->Refill();
}
}
NFS_BIND_CODE(0x00554ad0, nfs::frontend::Refill_554ad0);
NFS_DIAGNOSTIC_CODE(0x00554ad0, nfs::frontend::Refill_554ad0);
