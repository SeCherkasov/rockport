#include "game/frontend/career/rap_sheet_rival_bio.h"
#include "core/hook.h"

namespace nfs::frontend {
namespace {
__attribute__((noipa)) RapSheetRivalBioScreen* NFS_THISCALL InitializeRivalBio(
    RapSheetRivalBioScreen* screen, unsigned setup) {
    return screen->Initialize(setup);
}
void NFS_THISCALL DestroyRivalBio(RapSheetRivalBioScreen* screen) {
    screen->Destroy();
}
__attribute__((noipa)) RapSheetRivalBioScreen* NFS_THISCALL DeleteRivalBio(
    RapSheetRivalBioScreen* screen, unsigned flags) {
    return screen->Delete(flags);
}
__attribute__((noipa)) RapSheetRivalBioScreen* CreateRivalBio(void* setup) {
    return RapSheetRivalBioScreen::Create(setup);
}
void NFS_THISCALL NotifyRivalBio(RapSheetRivalBioScreen* screen, unsigned message,
                               unsigned, unsigned, unsigned) {
    screen->HandleMessage(message);
}
void NFS_THISCALL BindRivalBio(RapSheetRivalBioScreen* screen) {
    screen->BindRivalWidgets();
}
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00561320, nfs::frontend::InitializeRivalBio);
NFS_DIAGNOSTIC_CODE(0x00561320, nfs::frontend::InitializeRivalBio);
NFS_BIND_CODE(0x00561470, nfs::frontend::DestroyRivalBio);
NFS_DIAGNOSTIC_CODE(0x00561470, nfs::frontend::DestroyRivalBio);
NFS_BIND_CODE(0x00561450, nfs::frontend::DeleteRivalBio);
NFS_DIAGNOSTIC_CODE(0x00561450, nfs::frontend::DeleteRivalBio);
NFS_BIND_CODE(0x005713e0, nfs::frontend::CreateRivalBio);
NFS_DIAGNOSTIC_CODE(0x005713e0, nfs::frontend::CreateRivalBio);
NFS_BIND_CODE(0x00551c80, nfs::frontend::NotifyRivalBio);
NFS_DIAGNOSTIC_CODE(0x00551c80, nfs::frontend::NotifyRivalBio);
NFS_BIND_CODE(0x00551e90, nfs::frontend::BindRivalBio);
NFS_DIAGNOSTIC_CODE(0x00551e90, nfs::frontend::BindRivalBio);
