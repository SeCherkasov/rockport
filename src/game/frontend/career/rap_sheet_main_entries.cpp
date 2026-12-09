#include "game/frontend/career/rap_sheet_main.h"
#include "core/hook.h"

namespace nfs::frontend {
namespace {
RapSheetMainScreen* NFS_THISCALL InitializeRapSheetMain(RapSheetMainScreen* screen, void* setup) {
    return screen->Initialize(setup);
}
void NFS_THISCALL DestroyRapSheetMain(RapSheetMainScreen* screen) {
    screen->Destroy();
}
__attribute__((noipa)) RapSheetMainScreen* NFS_THISCALL DeleteRapSheetMain(
    RapSheetMainScreen* screen, unsigned flags) {
    return screen->Delete(flags);
}
__attribute__((noipa)) RapSheetMainScreen* CreateRapSheetMain(void* setup) {
    return RapSheetMainScreen::Create(setup);
}
void NFS_THISCALL PrepareRapSheetMain(RapSheetMainScreen* screen) {
    screen->Prepare();
}
void NFS_THISCALL RefreshRapSheetMain(RapSheetMainScreen* screen) {
    screen->RefreshRival();
}
void NFS_THISCALL ScrollRapSheetRival(RapSheetMainScreen* screen, int direction) {
    screen->ScrollRival(direction);
}
__attribute__((noipa)) void NFS_THISCALL NotifyRapSheetMain(
    RapSheetMainScreen* screen, unsigned message, void* payload, unsigned third, unsigned fourth) {
    screen->HandleMessage(message, payload, third, fourth);
}
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00561130, nfs::frontend::InitializeRapSheetMain);
NFS_DIAGNOSTIC_CODE(0x00561130, nfs::frontend::InitializeRapSheetMain);
NFS_BIND_CODE(0x00547690, nfs::frontend::DestroyRapSheetMain);
NFS_DIAGNOSTIC_CODE(0x00547690, nfs::frontend::DestroyRapSheetMain);
NFS_BIND_CODE(0x00551050, nfs::frontend::DeleteRapSheetMain);
NFS_DIAGNOSTIC_CODE(0x00551050, nfs::frontend::DeleteRapSheetMain);
NFS_BIND_CODE(0x00571320, nfs::frontend::CreateRapSheetMain);
NFS_DIAGNOSTIC_CODE(0x00571320, nfs::frontend::CreateRapSheetMain);
NFS_BIND_CODE(0x00551070, nfs::frontend::PrepareRapSheetMain);
NFS_DIAGNOSTIC_CODE(0x00551070, nfs::frontend::PrepareRapSheetMain);
NFS_BIND_CODE(0x0052ee50, nfs::frontend::RefreshRapSheetMain);
NFS_DIAGNOSTIC_CODE(0x0052ee50, nfs::frontend::RefreshRapSheetMain);
NFS_BIND_CODE(0x00551420, nfs::frontend::ScrollRapSheetRival);
NFS_DIAGNOSTIC_CODE(0x00551420, nfs::frontend::ScrollRapSheetRival);
NFS_BIND_CODE(0x0055a4d0, nfs::frontend::NotifyRapSheetMain);
NFS_DIAGNOSTIC_CODE(0x0055a4d0, nfs::frontend::NotifyRapSheetMain);
NFS_BIND_CODE(0x00547650, nfs::frontend::RapSheetMainScreen::TextureReadyCallback);
NFS_DIAGNOSTIC_CODE(0x00547650, nfs::frontend::RapSheetMainScreen::TextureReadyCallback);
