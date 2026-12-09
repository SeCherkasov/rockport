#include "core/hook.h"
#include "game/frontend/screens/pause_menu_screen.h"

namespace nfs::sweep18 {

// 0x00546360. Announce one of two keys by the byte at +0x148, refresh through
// 0x0051DB20 or 0x0052B4D0 depending on the registry word at +0x1964, ask
// 0x00571E80 for a flag, reset the four fields at +0x110..+0x11C when +0x129
// is set, hand the flag to the sub-object's seventeenth slot and tail into the
// object's own fourth.
void NFS_THISCALL Refresh_546360(void* self) {
    static_cast<::nfs::frontend::PauseMenuScreen*>(self)->Refresh();
}

}  // namespace nfs::sweep18

NFS_BIND_CODE(0x00546360, nfs::sweep18::Refresh_546360);
NFS_DIAGNOSTIC_CODE(0x00546360, nfs::sweep18::Refresh_546360);
