#include "game/frontend/garage/feshoppingcartitem.h"
#include "game/frontend/screens/screen_lifetime_entry.h"

#include "core/hook.h"

namespace nfs::frontend {
void* NFS_THISCALL Construct_7a9f90(void* self, unsigned part) {
    return static_cast<FEShoppingCartItem*>(self)->InitializeArgument(part);
}
void NFS_THISCALL Layout_7a5c80(void* self) {
    static_cast<FEShoppingCartItem*>(self)->Layout();
}
void NFS_THISCALL Unfocus_7a5e20(void* self) {
    static_cast<FEShoppingCartItem*>(self)->RemoveFocus();
}
void NFS_THISCALL Describe_7bb150(void* self) {
    static_cast<FEShoppingCartItem*>(self)->Refresh();
}
void NFS_THISCALL PublishSettingCaption_7b63a0(void* self) {
    static_cast<FEShoppingCartItem*>(self)->RefreshCaption();
}
}  // namespace nfs::frontend
namespace nfs::shape26 {
void NFS_THISCALL ClearBaseThenTwo_7a5c40(void* self) {
    static_cast<frontend::FEShoppingCartItem*>(self)->Show();
}
void NFS_THISCALL FEShoppingCartItem_Hide(void* self) {
    static_cast<frontend::FEShoppingCartItem*>(self)->Hide();
}
}  // namespace nfs::shape26
namespace nfs::sweep51 {
void NFS_THISCALL FEShoppingCartItem_SetFocus(void* self, unsigned token) {
    static_cast<frontend::FEShoppingCartItem*>(self)->SetFocus(token);
}
}  // namespace nfs::sweep51

NFS_BIND_CODE(0x007a9f90, nfs::frontend::Construct_7a9f90);
NFS_DIAGNOSTIC_CODE(0x007a9f90, nfs::frontend::Construct_7a9f90);
NFS_BIND_CODE(0x007a9fd0, nfs::frontend::FEShoppingCartItem::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x007a9fd0, nfs::frontend::FEShoppingCartItem::DestroyEntry);
NFS_BIND_CODE(0x007a9fb0, nfs::frontend::DeleteAfterScreenDestruction<nfs::frontend::FEShoppingCartItem, &nfs::frontend::FEShoppingCartItem::DestroyEntry>);
NFS_DIAGNOSTIC_CODE(0x007a9fb0, nfs::frontend::DeleteAfterScreenDestruction<nfs::frontend::FEShoppingCartItem, &nfs::frontend::FEShoppingCartItem::DestroyEntry>);
NFS_BIND_CODE(0x007a5c80, nfs::frontend::Layout_7a5c80);
NFS_DIAGNOSTIC_CODE(0x007a5c80, nfs::frontend::Layout_7a5c80);
NFS_BIND_CODE(0x007a5c40, nfs::shape26::ClearBaseThenTwo_7a5c40);
NFS_DIAGNOSTIC_CODE(0x007a5c40, nfs::shape26::ClearBaseThenTwo_7a5c40);
NFS_BIND_CODE(0x007a5c60, nfs::shape26::FEShoppingCartItem_Hide);
NFS_DIAGNOSTIC_CODE(0x007a5c60, nfs::shape26::FEShoppingCartItem_Hide);
NFS_BIND_CODE(0x007a5db0, nfs::sweep51::FEShoppingCartItem_SetFocus);
NFS_DIAGNOSTIC_CODE(0x007a5db0, nfs::sweep51::FEShoppingCartItem_SetFocus);
NFS_BIND_CODE(0x007a5e20, nfs::frontend::Unfocus_7a5e20);
NFS_DIAGNOSTIC_CODE(0x007a5e20, nfs::frontend::Unfocus_7a5e20);
NFS_BIND_CODE(0x007bb150, nfs::frontend::Describe_7bb150);
NFS_DIAGNOSTIC_CODE(0x007bb150, nfs::frontend::Describe_7bb150);
NFS_BIND_CODE(0x007b63a0, nfs::frontend::PublishSettingCaption_7b63a0);
NFS_DIAGNOSTIC_CODE(0x007b63a0, nfs::frontend::PublishSettingCaption_7b63a0);
