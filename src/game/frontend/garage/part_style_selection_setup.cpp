#include "game/frontend/packages/fepackage.h"
#include "game/frontend/garage/part_style_selection_detail.h"
#include "game/frontend/garage/carcustomizemanager.h"

namespace nfs::frontend {
using namespace part_style_detail;

void PartStyleSelectionScreen::BindNavigationButtons(void* firstPackage) {
    void* image = FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(firstPackage), 0x091c4a50u, FEObjectKind::Image);
    SetTagged_515bb0(image, 0x5bc);
    void* const package = Package(this);
    image = FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(package), 0x2d145be3u, FEObjectKind::Image);
    SetTagged_515bb0(image, 0x682);
}

void PartStyleSelectionScreen::RestoreStyle(void* selectedPart) {
    const int pending = Global<int>(NFS_AT(data_00905E38));
    if (pending != -1) {
        View(this)->style = pending;
        Global<int>(NFS_AT(data_00905E38)) = -1;
    } else if (selectedPart != nullptr) {
        const unsigned style = At<unsigned char>(selectedPart, 5) & 0x1fu;
        if (style != 4)
            View(this)->style = static_cast<int>(style);
    }
}

void PartStyleSelectionScreen::Setup() {
    void* const firstPackage = Package(this);
    View(this)->parts.details.labelHash = 0x94e73021u;
    BindNavigationButtons(firstPackage);
    void* const selectedPart = CarCustomizeManager::InstalledPart(0x2cu);
    RestoreStyle(selectedPart);
    void* volatile wanted = selectedPart;
    FillRows(wanted);
    RefreshSlot(this);
}

void PartStyleSelectionScreen::ResetScroll(bool reset) {
    if (!reset)
        return;
    View(this)->parts.field_11c = 0;
    View(this)->parts.field_119 = 1;
    View(this)->parts.field_11a = 0;
    View(this)->parts.field_110 = 0;
}

void PartStyleSelectionScreen::SelectRememberedPosition(void* list) {
    const int pending = Global<int>(NFS_AT(bss_009B9E84));
    if (pending != 0) {
        Position(this) = pending;
        const bool reset = View(this)->parts.field_129 != 0;
        const int position = Global<int>(NFS_AT(bss_009B9E84));
        ResetScroll(reset);
        Slot<void NFS_THISCALL(void*, int)>(list, 0x40)(list, position);
        Global<int>(NFS_AT(bss_009B9E84)) = 0;
    } else {
        const bool reset = View(this)->parts.field_129 != 0;
        const int position = Position(this);
        ResetScroll(reset);
        Slot<void NFS_THISCALL(void*, int)>(list, 0x40)(list, position);
    }
}

} // namespace nfs::frontend
