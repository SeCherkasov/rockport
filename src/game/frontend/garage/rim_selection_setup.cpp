#include "game/frontend/packages/fepackage.h"
#include "game/frontend/garage/rim_selection_detail.h"

namespace nfs::frontend {
using namespace rim_selection_detail;

void RimSelectionScreen::BindDiameterButtons() {
    void* image = FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(Package(this)), 0x091c4a50u, FEObjectKind::Image);
    SetTagged_515bb0(image, 0x5bc);
    image = FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(Package(this)), 0x2d145be3u, FEObjectKind::Image);
    SetTagged_515bb0(image, 0x682);
}

void RimSelectionScreen::ReadDiameterRange() {
    At<unsigned>(this, 0x15c) = 0xe167f7c8u;
    const int low = CarDiameterBound(0x5d);
    View(this)->diameter = low;
    View(this)->minimumDiameter = low;
    View(this)->maximumDiameter = CarDiameterBound(0x5e);
}

void RimSelectionScreen::RestoreDiameter() {
    void* const record = InstalledRim();
    const int remembered = Global<int>(NFS_AT(data_00905E38));
    if (remembered != -1) {
        View(this)->diameter = remembered;
        Global<int>(NFS_AT(data_00905E38)) = -1;
    } else if (record != nullptr) {
        View(this)->diameter = DiameterAttribute(record);
    }
}

void RimSelectionScreen::Setup() {
    BindDiameterButtons();
    ReadDiameterRange();
    RestoreDiameter();
    RebuildRows(-1);
    RefreshSelection(this);
}

void RimSelectionScreen::RebuildCurrentSelection() {
    void* const scroller = Scroller(this);
    void* const key = At<void*>(scroller, 0xc);
    void* entry = nullptr;
    if (key != nullptr)
        entry = Slot<void* NFS_THISCALL(void*, void*)>(scroller, 0x24)(scroller, key);
    RebuildRows(reinterpret_cast<int>(entry));
    RefreshSelection(this);
}

void RimSelectionScreen::StepDiameter(int direction) {
    const int current = View(this)->diameter;
    int wanted = current;
    if (direction == -1) {
        wanted = WrappedAdd(current, ~0u);
        if (wanted < View(this)->minimumDiameter)
            wanted = View(this)->maximumDiameter;
    } else if (direction == 1) {
        wanted = WrappedAdd(current, 1u);
        if (wanted > View(this)->maximumDiameter)
            wanted = View(this)->minimumDiameter;
    }
    if (wanted == current)
        return;
    View(this)->diameter = wanted;
    RebuildCurrentSelection();
}

unsigned RimSelectionScreen::CategoryFilter() const {
    switch (static_cast<const volatile RimSelectionScreen*>(this)->parts.category) {
        case 0x702:
            return 0x352d08d1u;
        case 0x703:
            return 0x9136u;
        case 0x704:
            return 0x9536u;
        case 0x705:
            return 0x02b77febu;
        case 0x706:
            return 0x0324ac97u;
        case 0x707:
            return 0x48e25793u;
        case 0x708:
            return 0xdd544a02u;
        case 0x709:
            return 0x648u;
        case 0x70a:
            return 0x1e6a3bu;
        case 0x70b:
            return 0x1c386bu;
        default:
            return 0;
    }
}

} // namespace nfs::frontend
