#include "game/frontend/career/safehouse_race_sheet.h"
#include "core/hook.h"

namespace nfs::frontend {
namespace {
__attribute__((noipa)) SafehouseRaceSheet* NFS_THISCALL InitializeRaceSheet(SafehouseRaceSheet* screen, void* setup) {
    return screen->Initialize(setup);
}
void NFS_THISCALL DestroyRaceSheet(SafehouseRaceSheet* screen) {
    screen->Destroy();
}
SafehouseRaceSheet* NFS_THISCALL DeleteRaceSheet(SafehouseRaceSheet* screen, unsigned flags) {
    return screen->Delete(flags);
}
SafehouseRaceSheet* NFS_THISCALL DeleteRaceList(void* list, unsigned flags) {
    auto* const screen = reinterpret_cast<SafehouseRaceSheet*>(
        static_cast<unsigned char*>(list) - offsetof(SafehouseRaceSheet, races));
    return screen->Delete(flags);
}
SafehouseRaceSheet* CreateRaceSheet(void* setup) {
    return SafehouseRaceSheet::Create(setup);
}
__attribute__((noipa)) unsigned char NFS_THISCALL AddRace(SafehouseRaceSheet* screen, race::RaceParameters* race) {
    return screen->AddRace(race);
}
void NFS_THISCALL RefillRaceSheet(SafehouseRaceSheet* screen) {
    screen->Refill();
}
void NFS_THISCALL RefreshRaceHeader(void* list) {
    auto* const screen = reinterpret_cast<SafehouseRaceSheet*>(
        static_cast<unsigned char*>(list) - offsetof(SafehouseRaceSheet, races));
    screen->RefreshHeader();
}
__attribute__((noipa)) void NFS_THISCALL NotifyRaceSheet(SafehouseRaceSheet* screen, unsigned message,
                                 unsigned object, unsigned first, unsigned second) {
    screen->HandleMessage(message, object, first, second);
}
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0055a760, nfs::frontend::InitializeRaceSheet);
NFS_DIAGNOSTIC_CODE(0x0055a760, nfs::frontend::InitializeRaceSheet);
NFS_BIND_CODE(0x0052f820, nfs::frontend::DestroyRaceSheet);
NFS_DIAGNOSTIC_CODE(0x0052f820, nfs::frontend::DestroyRaceSheet);
NFS_BIND_CODE(0x00547710, nfs::frontend::DeleteRaceSheet);
NFS_DIAGNOSTIC_CODE(0x00547710, nfs::frontend::DeleteRaceSheet);
NFS_BIND_CODE(0x0052f880, nfs::frontend::DeleteRaceList);
NFS_DIAGNOSTIC_CODE(0x0052f880, nfs::frontend::DeleteRaceList);
NFS_BIND_CODE(0x00570f00, nfs::frontend::CreateRaceSheet);
NFS_DIAGNOSTIC_CODE(0x00570f00, nfs::frontend::CreateRaceSheet);
NFS_BIND_CODE(0x0051f120, nfs::frontend::AddRace);
NFS_DIAGNOSTIC_CODE(0x0051f120, nfs::frontend::AddRace);
NFS_BIND_CODE(0x00547e30, nfs::frontend::RefillRaceSheet);
NFS_DIAGNOSTIC_CODE(0x00547e30, nfs::frontend::RefillRaceSheet);
NFS_BIND_CODE(0x00547730, nfs::frontend::RefreshRaceHeader);
NFS_DIAGNOSTIC_CODE(0x00547730, nfs::frontend::RefreshRaceHeader);
NFS_BIND_CODE(0x00551530, nfs::frontend::NotifyRaceSheet);
NFS_DIAGNOSTIC_CODE(0x00551530, nfs::frontend::NotifyRaceSheet);

namespace nfs::frontend {

void NFS_THISCALL NotifyRaceSheetFromInterface(void* face, unsigned message, unsigned object, unsigned first, unsigned second) {
    NotifyRaceSheet(reinterpret_cast<SafehouseRaceSheet*>(static_cast<char*>(face) - 0x2c),
                    message, object, first, second);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00559fb0, nfs::frontend::NotifyRaceSheetFromInterface);
NFS_DIAGNOSTIC_CODE(0x00559fb0, nfs::frontend::NotifyRaceSheetFromInterface);
