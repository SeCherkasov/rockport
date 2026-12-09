#include "game/frontend/garage/customize_number_screen.h"
#include "game/frontend/screens/screen_lifetime_entry.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend {
void NFS_THISCALL CustomizeNumberScreen::RouteMessage(
    CustomizeNumberScreen* self, unsigned message, unsigned, unsigned, unsigned) {
    self->HandleMessage(message);
}

void* NFS_THISCALL Construct_7be160(void* self, void* record) {
    return static_cast<CustomizeNumberScreen*>(self)->Initialize(record);
}
void NFS_THISCALL Destroy_7be220(void* self) {
    static_cast<CustomizeNumberScreen*>(self)->Destroy();
}
void NFS_THISCALL SyncNumberLists_7b8b80(void* self) {
    static_cast<CustomizeNumberScreen*>(self)->BuildNumberLists();
}
void NFS_THISCALL RefreshPartPair_7b8870(void* self) {
    static_cast<CustomizeNumberScreen*>(self)->Refresh();
}
}  // namespace nfs::frontend
namespace nfs::sweep51 {
void NFS_THISCALL Step_7be290(void* self, int direction) {
    static_cast<frontend::CustomizeNumberScreen*>(self)->StepArgument(direction);
}
void NFS_THISCALL ClearMarked_7b2b60(void* self) {
    static_cast<frontend::CustomizeNumberScreen*>(self)->ClearMarkedSelections();
}
}  // namespace nfs::sweep51
NFS_BIND_CODE(0x007be160, nfs::frontend::Construct_7be160);
NFS_DIAGNOSTIC_CODE(0x007be160, nfs::frontend::Construct_7be160);
NFS_BIND_CODE(0x007be220, nfs::frontend::Destroy_7be220);
NFS_DIAGNOSTIC_CODE(0x007be220, nfs::frontend::Destroy_7be220);
NFS_BIND_CODE(0x007be200, nfs::frontend::DeleteAfterScreenDestruction<nfs::frontend::CustomizeNumberScreen, &nfs::frontend::Destroy_7be220>);
NFS_DIAGNOSTIC_CODE(0x007be200, nfs::frontend::DeleteAfterScreenDestruction<nfs::frontend::CustomizeNumberScreen, &nfs::frontend::Destroy_7be220>);
NFS_BIND_CODE(0x00571920, nfs::frontend::CustomizeNumberScreen::Create);
NFS_DIAGNOSTIC_CODE(0x00571920, nfs::frontend::CustomizeNumberScreen::Create);
NFS_BIND_CODE(0x007be290, nfs::sweep51::Step_7be290);
NFS_DIAGNOSTIC_CODE(0x007be290, nfs::sweep51::Step_7be290);
NFS_BIND_CODE(0x007b8b80, nfs::frontend::SyncNumberLists_7b8b80);
NFS_DIAGNOSTIC_CODE(0x007b8b80, nfs::frontend::SyncNumberLists_7b8b80);
NFS_BIND_CODE(0x007b8870, nfs::frontend::RefreshPartPair_7b8870);
NFS_DIAGNOSTIC_CODE(0x007b8870, nfs::frontend::RefreshPartPair_7b8870);
NFS_BIND_CODE(0x007b2b60, nfs::sweep51::ClearMarked_7b2b60);
NFS_DIAGNOSTIC_CODE(0x007b2b60, nfs::sweep51::ClearMarked_7b2b60);
NFS_BIND_CODE(0x007c0b30, nfs::frontend::CustomizeNumberScreen::RouteMessage);
NFS_DIAGNOSTIC_CODE(0x007c0b30, nfs::frontend::CustomizeNumberScreen::RouteMessage);
