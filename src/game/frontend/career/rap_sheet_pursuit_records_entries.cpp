#include "game/frontend/career/rap_sheet_pursuit_records.h"
#include "core/hook.h"

namespace nfs::frontend {
namespace {
RapSheetPursuitRecordsScreen* NFS_THISCALL InitializePursuitRecords(
    RapSheetPursuitRecordsScreen* screen, void* setup) {
    return screen->Initialize(setup);
}
void NFS_THISCALL DestroyPursuitRecords(RapSheetPursuitRecordsScreen* screen) {
    screen->Destroy();
}
__attribute__((noipa)) RapSheetPursuitRecordsScreen* NFS_THISCALL DeletePursuitRecords(
    RapSheetPursuitRecordsScreen* screen, unsigned flags) {
    return screen->Delete(flags);
}
__attribute__((noipa)) RapSheetPursuitRecordsScreen* CreatePursuitRecords(void* setup) {
    return RapSheetPursuitRecordsScreen::Create(setup);
}
void NFS_THISCALL PopulatePursuitRecords(RapSheetPursuitRecordsScreen* screen) {
    screen->Populate();
}
__attribute__((noipa)) void NFS_THISCALL NotifyPursuitRecords(
    RapSheetPursuitRecordsScreen* screen, unsigned message, unsigned payload,
    unsigned, unsigned) {
    screen->HandleMessage(message, payload);
}
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00546fc0, nfs::frontend::InitializePursuitRecords);
NFS_DIAGNOSTIC_CODE(0x00546fc0, nfs::frontend::InitializePursuitRecords);
NFS_BIND_CODE(0x00547040, nfs::frontend::DestroyPursuitRecords);
NFS_DIAGNOSTIC_CODE(0x00547040, nfs::frontend::DestroyPursuitRecords);
NFS_BIND_CODE(0x00547020, nfs::frontend::DeletePursuitRecords);
NFS_DIAGNOSTIC_CODE(0x00547020, nfs::frontend::DeletePursuitRecords);
NFS_BIND_CODE(0x005711a0, nfs::frontend::CreatePursuitRecords);
NFS_DIAGNOSTIC_CODE(0x005711a0, nfs::frontend::CreatePursuitRecords);
NFS_BIND_CODE(0x0052e0c0, nfs::frontend::PopulatePursuitRecords);
NFS_DIAGNOSTIC_CODE(0x0052e0c0, nfs::frontend::PopulatePursuitRecords);
NFS_BIND_CODE(0x0052de40, nfs::frontend::NotifyPursuitRecords);
NFS_DIAGNOSTIC_CODE(0x0052de40, nfs::frontend::NotifyPursuitRecords);
