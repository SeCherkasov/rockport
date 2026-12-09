#include "game/frontend/screens/customize_sub_screen.h"
#include "game/frontend/screens/screen_lifetime_entry.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend {
void* NFS_THISCALL Construct_7c2990(void* self, void* setup) {
    return static_cast<CustomizeSubScreen*>(self)->Initialize(setup);
}

void NFS_THISCALL HandleRoutedScreen_7bb870(void* self, unsigned message,
                                             unsigned first, unsigned second, unsigned third) {
    static_cast<CustomizeSubScreen*>(self)->HandleMessageArguments(message, first, second, third);
}

void NFS_THISCALL RefreshPanel_7b1070(void* self) {
    static_cast<CustomizeSubScreen*>(self)->Refresh();
}

}  // namespace nfs::frontend

namespace nfs::sweep51 {
void NFS_THISCALL Dispatch_7bfbd0(void* self) {
    static_cast<::nfs::frontend::CustomizeSubScreen*>(self)->BuildCategories();
}

void NFS_THISCALL BindGroup1_7bbe40(void* self) {
    static_cast<::nfs::frontend::CustomizeSubScreen*>(self)->BuildCategory801();
}

void NFS_THISCALL BindGroup2_7bbfd0(void* self) {
    static_cast<::nfs::frontend::CustomizeSubScreen*>(self)->BuildCategory802();
}

void NFS_THISCALL BindGroup3_7bc210(void* self) {
    static_cast<::nfs::frontend::CustomizeSubScreen*>(self)->BuildCategory803();
}

void NFS_THISCALL BindGroup7_7bc3c0(void* self) {
    static_cast<::nfs::frontend::CustomizeSubScreen*>(self)->BuildCategory103();
}

void NFS_THISCALL BindGroup4_7bc730(void* self) {
    static_cast<::nfs::frontend::CustomizeSubScreen*>(self)->BuildCategory302();
}

void NFS_THISCALL BindGroup5_7bca60(void* self) {
    static_cast<::nfs::frontend::CustomizeSubScreen*>(self)->BuildCategory305();
}

void NFS_THISCALL BindGroup6_7bcbb0(void* self) {
    static_cast<::nfs::frontend::CustomizeSubScreen*>(self)->BuildCategory50x();
}

}  // namespace nfs::sweep51

NFS_BIND_CODE(0x00571740, nfs::frontend::CreateScreenFromArgumentCell<nfs::frontend::CustomizeSubScreen>);
NFS_DIAGNOSTIC_CODE(0x00571740, nfs::frontend::CreateScreenFromArgumentCell<nfs::frontend::CustomizeSubScreen>);
NFS_BIND_CODE(0x007c2990, nfs::frontend::Construct_7c2990);
NFS_DIAGNOSTIC_CODE(0x007c2990, nfs::frontend::Construct_7c2990);
NFS_BIND_CODE(0x007c2a00, nfs::frontend::DeleteAfterScreenDestruction<nfs::frontend::CustomizeSubScreen, &nfs::frontend::CustomizeSubScreen::DestroyEntry>);
NFS_DIAGNOSTIC_CODE(0x007c2a00, nfs::frontend::DeleteAfterScreenDestruction<nfs::frontend::CustomizeSubScreen, &nfs::frontend::CustomizeSubScreen::DestroyEntry>);
NFS_BIND_CODE(0x007c2a20, nfs::frontend::CustomizeSubScreen::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x007c2a20, nfs::frontend::CustomizeSubScreen::DestroyEntry);
NFS_BIND_CODE(0x007bb870, nfs::frontend::HandleRoutedScreen_7bb870);
NFS_DIAGNOSTIC_CODE(0x007bb870, nfs::frontend::HandleRoutedScreen_7bb870);
NFS_BIND_CODE(0x007b1070, nfs::frontend::RefreshPanel_7b1070);
NFS_DIAGNOSTIC_CODE(0x007b1070, nfs::frontend::RefreshPanel_7b1070);
NFS_BIND_CODE(0x007bfbd0, nfs::sweep51::Dispatch_7bfbd0);
NFS_DIAGNOSTIC_CODE(0x007bfbd0, nfs::sweep51::Dispatch_7bfbd0);
NFS_BIND_CODE(0x007bbe40, nfs::sweep51::BindGroup1_7bbe40);
NFS_DIAGNOSTIC_CODE(0x007bbe40, nfs::sweep51::BindGroup1_7bbe40);
NFS_BIND_CODE(0x007bbfd0, nfs::sweep51::BindGroup2_7bbfd0);
NFS_DIAGNOSTIC_CODE(0x007bbfd0, nfs::sweep51::BindGroup2_7bbfd0);
NFS_BIND_CODE(0x007bc210, nfs::sweep51::BindGroup3_7bc210);
NFS_DIAGNOSTIC_CODE(0x007bc210, nfs::sweep51::BindGroup3_7bc210);
NFS_BIND_CODE(0x007bc3c0, nfs::sweep51::BindGroup7_7bc3c0);
NFS_DIAGNOSTIC_CODE(0x007bc3c0, nfs::sweep51::BindGroup7_7bc3c0);
NFS_BIND_CODE(0x007bc730, nfs::sweep51::BindGroup4_7bc730);
NFS_DIAGNOSTIC_CODE(0x007bc730, nfs::sweep51::BindGroup4_7bc730);
NFS_BIND_CODE(0x007bca60, nfs::sweep51::BindGroup5_7bca60);
NFS_DIAGNOSTIC_CODE(0x007bca60, nfs::sweep51::BindGroup5_7bca60);
NFS_BIND_CODE(0x007bcbb0, nfs::sweep51::BindGroup6_7bcbb0);
NFS_DIAGNOSTIC_CODE(0x007bcbb0, nfs::sweep51::BindGroup6_7bcbb0);
