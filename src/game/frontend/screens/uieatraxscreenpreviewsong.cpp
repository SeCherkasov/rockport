#include "game/frontend/screens/uieatraxscreen.h"
#include "core/hook.h"

namespace nfs::sweep48 {
void NFS_THISCALL UIEATraxScreen_PreviewSong(void* self) {
    static_cast<::nfs::frontend::UIEATraxScreen*>(self)->PreviewSong();
}
}  // namespace nfs::sweep48

NFS_BIND_CODE(0x00550b30, nfs::sweep48::UIEATraxScreen_PreviewSong);
NFS_DIAGNOSTIC_CODE(0x00550b30, nfs::sweep48::UIEATraxScreen_PreviewSong);
