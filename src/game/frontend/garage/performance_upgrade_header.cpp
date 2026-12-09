#include "game/frontend/packages/fepackage.h"
#include "game/frontend/garage/customization_mode.h"
#include "game/attrib/vehicle/junkman_slot_operations.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include "game/frontend/garage/performance_upgrade_detail.h"

namespace nfs::frontend {

void PerformanceUpgradeScreen::HideDetailRows(int first) {
    for (int row = first; row < 3; ++row) {
        MarkSubtree(View(this)->detailText[row]);
        MarkSubtree(View(this)->detailIcon[row]);
        const unsigned hash = str::HashFormatted(reinterpret_cast<const char*>(NFS_AT(rdata_008B7A90)), row+1);
        MarkSubtree(FindIcon(this, hash));
    }
}

void PerformanceUpgradeScreen::RefreshGauges() {
    const int level = At<int>(Selected(this), 0x14);
    const int kind = At<int>(Selected(this), 0x18);
    static_cast<CarCustomizeManager*>(Menu())->ApplyPreviewLevel(
        static_cast<unsigned>(kind), static_cast<unsigned>(level));
    acceleration.control.SetValue(BlendedWord(2));
    handling.control.SetValue(BlendedWord(1));
    topSpeed.control.SetValue(BlendedWord(0));
    RefreshGauge(acceleration);
    RefreshGauge(handling);
    RefreshGauge(topSpeed);
}

struct PerformanceUpgradeScreen::DetailImage {
    PerformanceUpgradeScreen* screen;
    int kind;
    int value;
    int row;
    unsigned handle[5];
    bool armed = true;
};

void PerformanceUpgradeScreen::PublishImageBody(void* payload) {
    auto& state = *static_cast<DetailImage*>(payload);
    const unsigned texture = CodeAt<unsigned NFS_THISCALL(void*, int, int, int)>(0x007b2bd0u)(state.screen, state.kind, state.value, state.row);
    const unsigned icon = str::HashFormatted(reinterpret_cast<const char*>(NFS_AT(rdata_008B7A90)), state.row+1);
    if (render::GetTextureInfo_503400(texture, 0, 0) != nullptr) {
        ClearSubtree(FindIcon(state.screen, icon));
        void* const image = FEPackage::FindCurrentObjectByHash(
            static_cast<const char*>(Package(state.screen)), icon, FEObjectKind::Image);
        SetField24_515b90(image, texture);
    }
    else MarkSubtree(FindIcon(state.screen, icon));
    state.armed = false;
    ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(state.handle));
}

void PerformanceUpgradeScreen::ReleaseImage(void* payload) {
    auto& state = *static_cast<DetailImage*>(payload);
    if (state.armed) {
        state.armed = false;
        ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(state.handle));
    }
}

void PerformanceUpgradeScreen::PublishDetailImage(int kind, int value, int row) {
    DetailImage state;
    state.screen = this;
    state.kind = kind;
    state.value = value;
    state.row = row;
    CodeAt<void* NFS_THISCALL(void*, unsigned, unsigned, void*)>(0x0051e1a0u)(state.handle, At<unsigned>(CarState(), 4), 0, nullptr);
    platform::RunWithRuntimeCleanup(PublishImageBody, ReleaseImage, &state);
}

void PerformanceUpgradeScreen::PublishDetailRows(int kind, int value, int count) {
    for (int row = 0; row < count; ++row) {
        const unsigned char induction = IsInductionOne_7afae0(Menu());
        const unsigned label = CodeAt<unsigned NFS_THISCALL(void*, int, int, int, unsigned char)>(0x007a71a0u)(this, kind, value, row+1, induction);
        if (CodeAt<unsigned char(unsigned)>(0x0056bc00u)(label) != 0) {
            ClearSubtree(View(this)->detailText[row]);
            ClearSubtree(View(this)->detailIcon[row]);
            void* const package = Package(this);
            const unsigned widget = At<unsigned>(View(this)->detailText[row], 0x10);
            ::nfs::frontend::language::SetObjectTextKey(package, widget, label);
        }
        else {
            MarkSubtree(View(this)->detailText[row]);
            MarkSubtree(View(this)->detailIcon[row]);
        }
        PublishDetailImage(kind, value, row);
    }
    HideDetailRows(count);
}

void PerformanceUpgradeScreen::PublishLevelCaption(int kind, int level) {
    unsigned caption;
    if (At<int>(Selected(this), 0x14) == 7)
        caption = 0xedd14807u;
    else caption = str::HashFormatted(reinterpret_cast<const char*>(NFS_AT(rdata_008B7A84)), WrappedLevel(level, 6, attrib::JunkmanSlotOperations::ReadMaxLevel(Car(), kind)));
    PublishField_515c00(View(this)->parts.menu.label, caption);
}

void PerformanceUpgradeScreen::RefreshHeader() {
    const int length = CodeAt<int NFS_THISCALL(void*, int)>(0x0045d3a0u)(reinterpret_cast<unsigned char*>(&parts)+0x30, 0);
    if (length == View(this)->parts.field_ec) {
        acceleration.control.SetValue(0x3f000000u);
        handling.control.SetValue(0x3ea8f5c3u);
        topSpeed.control.SetValue(0x3e2e147bu);
        RefreshGauge(acceleration);
        RefreshGauge(handling);
        RefreshGauge(topSpeed);
        HideDetailRows(0);
        MarkSubtree(FindIcon(this, 0x8d1559a4u));
        parts.Rebuild();
        PublishField_515c00(View(this)->parts.menu.label, 0x69c270c3u);
        return;
    }
    RefreshGauges();
    const int kind = At<int>(Selected(this), 0x18);
    int level = At<int>(Selected(this), 0x14);
    int value = WrappedLevel(level, LevelBonus(kind), attrib::JunkmanSlotOperations::ReadMaxLevel(Car(), kind));
    int count = 3;
    if (::nfs::frontend::customization_mode::IsBackRoom() != 0 || level == 7) {
        level = 0;
        value = 0;
        count = 1;
    }
    PublishDetailRows(kind, value, count);
    parts.Rebuild();
    PublishLevelCaption(kind, level);
}
} // namespace nfs::frontend
