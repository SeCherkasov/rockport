#include "game/frontend/screens/car_part_browser_screen.h"
#include "game/frontend/screens/screen_lifetime_entry.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend {
void NFS_THISCALL CarPartBrowserScreen::RouteMessage(
    CarPartBrowserScreen* self, unsigned message, void* data, unsigned, unsigned) {
    self->HandleMessage(message, data);
}

void* NFS_THISCALL Construct_7c3e10(void* self, void* setup) {
    return static_cast<CarPartBrowserScreen*>(self)->Initialize(setup);
}

void NFS_THISCALL Destroy_7be950(void* self) {
    static_cast<CarPartBrowserScreen*>(self)->Destroy();
}

void NFS_THISCALL RebuildPartList_7bea80(void* self) {
    static_cast<CarPartBrowserScreen*>(self)->RebuildPartList();
}

void NFS_THISCALL RefreshPartInfo_7b3a30(void* self) {
    static_cast<CarPartBrowserScreen*>(self)->RefreshPartInfo();
}

void NFS_THISCALL Refresh_7c3a50(void* self) {
    static_cast<CarPartBrowserScreen*>(self)->RefreshCar();
}

void NFS_THISCALL ApplyPart_7b3970(void* self) {
    static_cast<CarPartBrowserScreen*>(self)->PreviewPart();
}

void NFS_THISCALL ApplyPart_7b39d0(void* self) {
    static_cast<CarPartBrowserScreen*>(self)->ApplyPart();
}
}  // namespace nfs::frontend

namespace nfs::sweep37 {
void NFS_THISCALL BuildBrowserLists_7b37a0(void* self) {
    static_cast<frontend::CarPartBrowserScreen*>(self)->BuildFilterLists();
}
}  // namespace nfs::sweep37

NFS_BIND_CODE(0x007c3e10, nfs::frontend::Construct_7c3e10);
NFS_DIAGNOSTIC_CODE(0x007c3e10, nfs::frontend::Construct_7c3e10);
NFS_BIND_CODE(0x007be950, nfs::frontend::Destroy_7be950);
NFS_DIAGNOSTIC_CODE(0x007be950, nfs::frontend::Destroy_7be950);
NFS_BIND_CODE(0x007c13f0, nfs::frontend::DeleteAfterScreenDestruction<nfs::frontend::CarPartBrowserScreen, &nfs::frontend::Destroy_7be950>);
NFS_DIAGNOSTIC_CODE(0x007c13f0, nfs::frontend::DeleteAfterScreenDestruction<nfs::frontend::CarPartBrowserScreen, &nfs::frontend::Destroy_7be950>);
NFS_BIND_CODE(0x007b37a0, nfs::sweep37::BuildBrowserLists_7b37a0);
NFS_DIAGNOSTIC_CODE(0x007b37a0, nfs::sweep37::BuildBrowserLists_7b37a0);
NFS_BIND_CODE(0x007bea80, nfs::frontend::RebuildPartList_7bea80);
NFS_DIAGNOSTIC_CODE(0x007bea80, nfs::frontend::RebuildPartList_7bea80);
NFS_BIND_CODE(0x007b3a30, nfs::frontend::RefreshPartInfo_7b3a30);
NFS_DIAGNOSTIC_CODE(0x007b3a30, nfs::frontend::RefreshPartInfo_7b3a30);
NFS_BIND_CODE(0x007c3a50, nfs::frontend::Refresh_7c3a50);
NFS_DIAGNOSTIC_CODE(0x007c3a50, nfs::frontend::Refresh_7c3a50);
NFS_BIND_CODE(0x007c3b10, nfs::frontend::CarPartBrowserScreen::RouteMessage);
NFS_DIAGNOSTIC_CODE(0x007c3b10, nfs::frontend::CarPartBrowserScreen::RouteMessage);
NFS_BIND_CODE(0x007b3970, nfs::frontend::ApplyPart_7b3970);
NFS_DIAGNOSTIC_CODE(0x007b3970, nfs::frontend::ApplyPart_7b3970);
NFS_BIND_CODE(0x007b39d0, nfs::frontend::ApplyPart_7b39d0);
NFS_DIAGNOSTIC_CODE(0x007b39d0, nfs::frontend::ApplyPart_7b39d0);
NFS_BIND_CODE(0x00571620, nfs::frontend::CreateScreenFromArgumentCell<nfs::frontend::CarPartBrowserScreen>);
NFS_DIAGNOSTIC_CODE(0x00571620, nfs::frontend::CreateScreenFromArgumentCell<nfs::frontend::CarPartBrowserScreen>);
