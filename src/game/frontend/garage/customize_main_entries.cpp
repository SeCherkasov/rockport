#include "game/frontend/garage/customize_main_screen.h"
#include "game/frontend/screens/screen_lifetime_entry.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend {
void* NFS_THISCALL Construct_7c3920(void* self, void* record) {
    return static_cast<CustomizeMainScreen*>(self)->Initialize(record);
}
void NFS_THISCALL Setup_7bfff0(void* self) {
    static_cast<CustomizeMainScreen*>(self)->Setup();
}
void NFS_THISCALL SetLabel_7a66d0(void* self, bool enabled) {
    const auto* const byte = reinterpret_cast<const volatile unsigned char*>(&enabled);
    static_cast<CustomizeMainScreen*>(self)->SetModeLabel(*byte != 0);
}
void NFS_THISCALL Toggle_7bfc50(void* self) {
    static_cast<CustomizeMainScreen*>(self)->ToggleGarageMode();
}
void NFS_THISCALL Refresh_7b1210(void* self) {
    static_cast<CustomizeMainScreen*>(self)->Refresh();
}
void NFS_THISCALL Notify_7bfd30(void* self, unsigned message, unsigned first,
                              unsigned second, unsigned third) {
    static_cast<CustomizeMainScreen*>(self)->HandleMessageArguments(
        message, first, second, third);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005716e0, nfs::frontend::CreateScreenFromArgumentCell<nfs::frontend::CustomizeMainScreen>);
NFS_DIAGNOSTIC_CODE(0x005716e0, nfs::frontend::CreateScreenFromArgumentCell<nfs::frontend::CustomizeMainScreen>);
NFS_BIND_CODE(0x007c3920, nfs::frontend::Construct_7c3920);
NFS_DIAGNOSTIC_CODE(0x007c3920, nfs::frontend::Construct_7c3920);
NFS_BIND_CODE(0x007c3a10, nfs::frontend::DeleteAfterScreenDestruction<nfs::frontend::CustomizeMainScreen, &nfs::frontend::CustomizeMainScreen::DestroyEntry>);
NFS_DIAGNOSTIC_CODE(0x007c3a10, nfs::frontend::DeleteAfterScreenDestruction<nfs::frontend::CustomizeMainScreen, &nfs::frontend::CustomizeMainScreen::DestroyEntry>);
NFS_BIND_CODE(0x007c3a30, nfs::frontend::CustomizeMainScreen::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x007c3a30, nfs::frontend::CustomizeMainScreen::DestroyEntry);
NFS_BIND_CODE(0x007bfff0, nfs::frontend::Setup_7bfff0);
NFS_DIAGNOSTIC_CODE(0x007bfff0, nfs::frontend::Setup_7bfff0);
NFS_BIND_CODE(0x007b1210, nfs::frontend::Refresh_7b1210);
NFS_DIAGNOSTIC_CODE(0x007b1210, nfs::frontend::Refresh_7b1210);
NFS_BIND_CODE(0x007bfd30, nfs::frontend::Notify_7bfd30);
NFS_DIAGNOSTIC_CODE(0x007bfd30, nfs::frontend::Notify_7bfd30);
NFS_BIND_CODE(0x007bfc50, nfs::frontend::Toggle_7bfc50);
NFS_DIAGNOSTIC_CODE(0x007bfc50, nfs::frontend::Toggle_7bfc50);
NFS_BIND_CODE(0x007a66d0, nfs::frontend::SetLabel_7a66d0);
NFS_DIAGNOSTIC_CODE(0x007a66d0, nfs::frontend::SetLabel_7a66d0);
