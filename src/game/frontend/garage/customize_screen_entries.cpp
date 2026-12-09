#include "game/frontend/garage/customize_screen.h"
#include "game/frontend/screens/screen_lifetime_entry.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend {
void* NFS_THISCALL ConstructHeatMeterPanel_7bb3e0(void* self, void* record) {
    return static_cast<CustomizeScreen*>(self)->InitializeArgument(record);
}
int NFS_THISCALL AddBindingRow_7bb560(void* self, unsigned data,
                                     unsigned name, unsigned help, unsigned action) {
    return static_cast<CustomizeScreen*>(self)->AppendOptionArguments(data, name, help, action);
}
void NFS_THISCALL RouteShowcaseMessage_7bb680(void* self, unsigned message,
                                            unsigned first, unsigned second, unsigned third) {
    static_cast<CustomizeScreen*>(self)->HandleMessageArguments(message, first, second, third);
}
void* NFS_THISCALL ConstructBindingRow_7a9fe0(void* self, unsigned data,
    unsigned name, unsigned help, unsigned action, unsigned group) {
    return static_cast<CustomizeMainOption*>(self)->InitializeArguments(data, name, help, action, group);
}
}  // namespace nfs::frontend

namespace nfs::net {
void NFS_THISCALL Refresh_7b0e00(void* self) {
    static_cast<frontend::CustomizeScreen*>(self)->Refresh();
}
}  // namespace nfs::net

NFS_BIND_CODE(0x007bb3e0, nfs::frontend::ConstructHeatMeterPanel_7bb3e0);
NFS_DIAGNOSTIC_CODE(0x007bb3e0, nfs::frontend::ConstructHeatMeterPanel_7bb3e0);
NFS_BIND_CODE(0x007bb540, nfs::frontend::CustomizeScreen::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x007bb540, nfs::frontend::CustomizeScreen::DestroyEntry);
NFS_BIND_CODE(0x007bfbb0, nfs::frontend::DeleteAfterScreenDestruction<nfs::frontend::CustomizeScreen, &nfs::frontend::CustomizeScreen::DestroyEntry>);
NFS_DIAGNOSTIC_CODE(0x007bfbb0, nfs::frontend::DeleteAfterScreenDestruction<nfs::frontend::CustomizeScreen, &nfs::frontend::CustomizeScreen::DestroyEntry>);
NFS_BIND_CODE(0x007b0e00, nfs::net::Refresh_7b0e00);
NFS_DIAGNOSTIC_CODE(0x007b0e00, nfs::net::Refresh_7b0e00);
NFS_BIND_CODE(0x007bb680, nfs::frontend::RouteShowcaseMessage_7bb680);
NFS_DIAGNOSTIC_CODE(0x007bb680, nfs::frontend::RouteShowcaseMessage_7bb680);
NFS_BIND_CODE(0x007bb560, nfs::frontend::AddBindingRow_7bb560);
NFS_DIAGNOSTIC_CODE(0x007bb560, nfs::frontend::AddBindingRow_7bb560);
NFS_BIND_CODE(0x007a9fe0, nfs::frontend::ConstructBindingRow_7a9fe0);
NFS_DIAGNOSTIC_CODE(0x007a9fe0, nfs::frontend::ConstructBindingRow_7a9fe0);
