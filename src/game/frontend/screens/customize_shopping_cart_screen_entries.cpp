#include "game/frontend/screens/customize_shopping_cart_screen.h"
#include "game/frontend/screens/screen_lifetime_entry.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend {
void* NFS_THISCALL Construct_7b6d70(void* self, void* setup) { return static_cast<CustomizeShoppingCartScreen*>(self)->Initialize(setup); }
void NFS_THISCALL Refresh_7b0c30(void* self) { static_cast<CustomizeShoppingCartScreen*>(self)->Refresh(); }
void NFS_THISCALL UpdateProgressScreen_7b0620(void* self) { static_cast<CustomizeShoppingCartScreen*>(self)->UpdateDetails(); }
void NFS_THISCALL HandleBoard_7bb240(void* self, unsigned message, void* payload, unsigned third, unsigned fourth) {
    static_cast<CustomizeShoppingCartScreen*>(self)->HandleMessage(message, payload, third, fourth);
}
void NFS_THISCALL AddWidget_7b09f0(void* self, unsigned part) { static_cast<CustomizeShoppingCartScreen*>(self)->AppendPendingPartArgument(part); }
void NFS_THISCALL Reset_7b0b70(void* self) { static_cast<CustomizeShoppingCartScreen*>(self)->ResetSelection(); }
void NFS_THISCALL BuildCountedRows_7b01f0(void* self) { static_cast<CustomizeShoppingCartScreen*>(self)->PublishCounts(); }
bool NFS_THISCALL CanAfford_7b0170(void*) { return CustomizeShoppingCartScreen::CanAfford(); }
}  // namespace nfs::frontend
namespace nfs::sweep51 {
void NFS_THISCALL ToggleThenSelect_7b00e0(void* self) { static_cast<frontend::CustomizeShoppingCartScreen*>(self)->ToggleSelectedPart(); }
}  // namespace nfs::sweep51

NFS_BIND_CODE(0x007b6d70, nfs::frontend::Construct_7b6d70);
NFS_DIAGNOSTIC_CODE(0x007b6d70, nfs::frontend::Construct_7b6d70);
NFS_BIND_CODE(0x007b6ea0, nfs::frontend::CustomizeShoppingCartScreen::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x007b6ea0, nfs::frontend::CustomizeShoppingCartScreen::DestroyEntry);
NFS_BIND_CODE(0x007b6e80, nfs::frontend::DeleteAfterScreenDestruction<nfs::frontend::CustomizeShoppingCartScreen, &nfs::frontend::CustomizeShoppingCartScreen::DestroyEntry>);
NFS_DIAGNOSTIC_CODE(0x007b6e80, nfs::frontend::DeleteAfterScreenDestruction<nfs::frontend::CustomizeShoppingCartScreen, &nfs::frontend::CustomizeShoppingCartScreen::DestroyEntry>);
NFS_BIND_CODE(0x005717a0, nfs::frontend::CustomizeShoppingCartScreen::Create);
NFS_DIAGNOSTIC_CODE(0x005717a0, nfs::frontend::CustomizeShoppingCartScreen::Create);
NFS_BIND_CODE(0x007b0c30, nfs::frontend::Refresh_7b0c30);
NFS_DIAGNOSTIC_CODE(0x007b0c30, nfs::frontend::Refresh_7b0c30);
NFS_BIND_CODE(0x007b0620, nfs::frontend::UpdateProgressScreen_7b0620);
NFS_DIAGNOSTIC_CODE(0x007b0620, nfs::frontend::UpdateProgressScreen_7b0620);
NFS_BIND_CODE(0x007bb240, nfs::frontend::HandleBoard_7bb240);
NFS_DIAGNOSTIC_CODE(0x007bb240, nfs::frontend::HandleBoard_7bb240);
NFS_BIND_CODE(0x007b09f0, nfs::frontend::AddWidget_7b09f0);
NFS_DIAGNOSTIC_CODE(0x007b09f0, nfs::frontend::AddWidget_7b09f0);
NFS_BIND_CODE(0x007b0b70, nfs::frontend::Reset_7b0b70);
NFS_DIAGNOSTIC_CODE(0x007b0b70, nfs::frontend::Reset_7b0b70);
NFS_BIND_CODE(0x007b00e0, nfs::sweep51::ToggleThenSelect_7b00e0);
NFS_DIAGNOSTIC_CODE(0x007b00e0, nfs::sweep51::ToggleThenSelect_7b00e0);
NFS_BIND_CODE(0x007b01f0, nfs::frontend::BuildCountedRows_7b01f0);
NFS_DIAGNOSTIC_CODE(0x007b01f0, nfs::frontend::BuildCountedRows_7b01f0);
NFS_BIND_CODE(0x007b0170, nfs::frontend::CanAfford_7b0170);
NFS_DIAGNOSTIC_CODE(0x007b0170, nfs::frontend::CanAfford_7b0170);
