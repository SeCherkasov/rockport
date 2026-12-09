#include "game/frontend/screens/uieatraxscreen.h"
#include "core/hook.h"

namespace nfs::frontend {
void NFS_THISCALL ScrollOrderState_51df50(void* self, unsigned message) {
    static_cast<UIEATraxScreen*>(self)->ChangePlaybackOrder(message);
}
void NFS_THISCALL ScrollPlayability_51e000(void* self, unsigned message) {
    static_cast<UIEATraxScreen*>(self)->ChangePlayability(message);
}
void NFS_THISCALL ReInsertSongs_51e110(void* self) {
    static_cast<UIEATraxScreen*>(self)->CommitRowOrder();
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0051df50, nfs::frontend::ScrollOrderState_51df50);
NFS_DIAGNOSTIC_CODE(0x0051df50, nfs::frontend::ScrollOrderState_51df50);

NFS_BIND_CODE(0x0051e000, nfs::frontend::ScrollPlayability_51e000);
NFS_DIAGNOSTIC_CODE(0x0051e000, nfs::frontend::ScrollPlayability_51e000);

NFS_BIND_CODE(0x0051e110, nfs::frontend::ReInsertSongs_51e110);
NFS_DIAGNOSTIC_CODE(0x0051e110, nfs::frontend::ReInsertSongs_51e110);
