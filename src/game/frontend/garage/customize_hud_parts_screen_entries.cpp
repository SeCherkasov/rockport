#include "game/frontend/garage/customize_hud_parts_screen.h"
#include "game/frontend/screens/screen_lifetime_entry.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend {
void* NFS_THISCALL Construct_7c00c0(void* self, void* setup) {
    return static_cast<CustomizeHudPartsScreen*>(self)->Initialize(setup);
}
void NFS_THISCALL Destroy_7bcff0(void* self) {
    static_cast<CustomizeHudPartsScreen*>(self)->Destroy();
}
void NFS_THISCALL HandleShowcaseList_7b7380(void* self, unsigned message,
    void* first, void* second, void* third) {
    static_cast<CustomizeHudPartsScreen*>(self)->HandleMessageArguments(message, first, second, third);
}
void NFS_THISCALL Fill_7bd060(void* self) {
    static_cast<CustomizeHudPartsScreen*>(self)->FillOptions();
}
void NFS_THISCALL Refresh_7b1db0(void* self) {
    static_cast<CustomizeHudPartsScreen*>(self)->Refresh();
}
void NFS_THISCALL RefreshTachFromField_7b1970(void* self) {
    static_cast<CustomizeHudPartsScreen*>(self)->RefreshTachometer();
}
void NFS_THISCALL CustomizeParts_SetHUDColors(void* self) {
    static_cast<CustomizeHudPartsScreen*>(self)->RefreshColors();
}
void NFS_THISCALL Probe_7b7670(void* self) {
    static_cast<CustomizeHudPartsScreen*>(self)->BeginGaugeProbe();
}
void NFS_THISCALL ShowObject_7a6d80(void* self) {
    static_cast<CustomizeHudPartsScreen*>(self)->ShowHud();
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x007c00c0, nfs::frontend::Construct_7c00c0);
NFS_DIAGNOSTIC_CODE(0x007c00c0, nfs::frontend::Construct_7c00c0);
NFS_BIND_CODE(0x007bcff0, nfs::frontend::Destroy_7bcff0);
NFS_DIAGNOSTIC_CODE(0x007bcff0, nfs::frontend::Destroy_7bcff0);
NFS_BIND_CODE(0x007c01d0, nfs::frontend::DeleteAfterScreenDestruction<nfs::frontend::CustomizeHudPartsScreen, &nfs::frontend::Destroy_7bcff0>);
NFS_DIAGNOSTIC_CODE(0x007c01d0, nfs::frontend::DeleteAfterScreenDestruction<nfs::frontend::CustomizeHudPartsScreen, &nfs::frontend::Destroy_7bcff0>);
NFS_BIND_CODE(0x00571800, nfs::frontend::CustomizeHudPartsScreen::Create);
NFS_DIAGNOSTIC_CODE(0x00571800, nfs::frontend::CustomizeHudPartsScreen::Create);
NFS_BIND_CODE(0x007bd060, nfs::frontend::Fill_7bd060);
NFS_DIAGNOSTIC_CODE(0x007bd060, nfs::frontend::Fill_7bd060);
NFS_BIND_CODE(0x007b1db0, nfs::frontend::Refresh_7b1db0);
NFS_DIAGNOSTIC_CODE(0x007b1db0, nfs::frontend::Refresh_7b1db0);
NFS_BIND_CODE(0x007b7380, nfs::frontend::HandleShowcaseList_7b7380);
NFS_DIAGNOSTIC_CODE(0x007b7380, nfs::frontend::HandleShowcaseList_7b7380);
NFS_BIND_CODE(0x007b1970, nfs::frontend::RefreshTachFromField_7b1970);
NFS_DIAGNOSTIC_CODE(0x007b1970, nfs::frontend::RefreshTachFromField_7b1970);
NFS_BIND_CODE(0x007b1ab0, nfs::frontend::CustomizeParts_SetHUDColors);
NFS_DIAGNOSTIC_CODE(0x007b1ab0, nfs::frontend::CustomizeParts_SetHUDColors);
NFS_BIND_CODE(0x007b7670, nfs::frontend::Probe_7b7670);
NFS_DIAGNOSTIC_CODE(0x007b7670, nfs::frontend::Probe_7b7670);
NFS_BIND_CODE(0x007a6d80, nfs::frontend::ShowObject_7a6d80);
NFS_DIAGNOSTIC_CODE(0x007a6d80, nfs::frontend::ShowObject_7a6d80);
