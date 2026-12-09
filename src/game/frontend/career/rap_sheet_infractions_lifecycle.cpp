#include "game/frontend/screens/arrayscrollermenu.h"
#include "game/frontend/career/rap_sheet_infractions_detail.h"
#include "game/frontend/packages/package_manager.h"

namespace nfs::frontend {
using namespace infractions_detail;
struct RapSheetInfractionsScreen::Lifetime {
    RapSheetInfractionsScreen* screen;
    volatile unsigned& scratch;
    void* setup;
    bool baseConstructed = false;
};
void RapSheetInfractionsScreen::Unwind(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (!state.baseConstructed) return;
    state.baseConstructed = false;
    ::nfs::frontend::ArrayScrollerMenu::Destroy(state.screen);
}
struct RapSheetInfractionsScreen::WidgetConstruction {
    InfractionWidgetRow* block;
    void* category;
    void* outstanding;
    void* total;
    bool credited = true;
};
void RapSheetInfractionsScreen::ReleaseWidgetRow(void* payload) {
    auto& state = *static_cast<WidgetConstruction*>(payload);
    if (!state.credited) return;
    state.credited = false;
    ::nfs::memory::runtime::Release(state.block);
}
void RapSheetInfractionsScreen::ConstructWidgetRow(void* payload) {
    auto& state = *static_cast<WidgetConstruction*>(payload);
    if (state.block != nullptr) {
        Construct_588100(state.block, reinterpret_cast<unsigned>(state.category));
        auto& row = *static_cast<volatile InfractionWidgetRow*>(state.block);
        row.table = NFS_AT(rdata_0089C2BC, 0xC);
        row.category = state.category;
        row.outstanding = state.outstanding;
        row.total = state.total;
    }
    state.credited = false;
}
void* RapSheetInfractionsScreen::FindTextWidget(const char* package, unsigned key) {
    if (package == nullptr) return nullptr;
    void* const wrapper = Engine();
    if (TextLength(package) == 0) return nullptr;
    void* owner;
    if (Global<int>(NFS_AT(bss_0091D218)) > 0) {
        owner = FEPackageManager::Current()->FindPackage(package);
    } else {
        owner = FindByName_5b5b70(Field(At<void*>(wrapper, 0), 0xD8), package);
        if (owner == nullptr) owner = FindByName_5b7580(At<void*>(wrapper, 0), package);
    }
    if (owner == nullptr) return nullptr;
    void* const widget = FindByMatcher(owner, Pointer(key));
    return widget != nullptr && At<unsigned>(widget, 0x18) == 2 ? widget : nullptr;
}
void RapSheetInfractionsScreen::BuildWidgetRows(volatile unsigned& rowCell) {
    auto& fields = *static_cast<volatile RapSheetInfractionsScreen*>(this);
    rowCell = 1;
    for (;;) {
        unsigned index = rowCell;
        const char* package = fields.base.packageName;
        unsigned key = str::HashFormatted(Text(NFS_AT(rdata_0089E610)), index);
        void* const category = FindTextWidget(package, key);
        index = rowCell;
        package = fields.base.packageName;
        key = str::HashFormatted(Text(NFS_AT(rdata_0089E600)), index);
        void* const outstanding = FindTextWidget(package, key);
        index = rowCell;
        package = fields.base.packageName;
        key = str::HashFormatted(Text(NFS_AT(rdata_0089E5F0)), index);
        void* const total = FindTextWidget(package, key);
        auto* const block = static_cast<InfractionWidgetRow*>(memory::runtime::Allocate(0x20));
        WidgetConstruction state{block, category, outstanding, total};
        platform::RunWithRuntimeCleanup(ConstructWidgetRow, ReleaseWidgetRow, &state);
        Link_5881f0(&infractions, block);
        const unsigned columns = static_cast<unsigned>(fields.infractions.columnStride);
        const unsigned count = static_cast<unsigned>(fields.infractions.visibleCount);
        const unsigned oldRow = rowCell;
        rowCell = oldRow + 1u;
        if (std::bit_cast<int>(oldRow) >= std::bit_cast<int>(columns * count)) break;
    }
}
void RapSheetInfractionsScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    ArrayScrollerMenu::Initialize(screen, state.setup, 1, 8, 0);
    auto& fields = *static_cast<volatile RapSheetInfractionsScreen*>(screen);
    const unsigned columns = static_cast<unsigned>(fields.infractions.columnStride);
    const unsigned count = static_cast<unsigned>(fields.infractions.visibleCount);
    state.baseConstructed = true;
    fields.base.table = NFS_AT(rdata_0089E624, 0xC);
    fields.infractions.table = NFS_AT(rdata_0089E624);
    fields.showOutstanding = 1;
    if (std::bit_cast<int>(columns * count) > 0) screen->BuildWidgetRows(state.scratch);
    screen->RebuildRows();
    state.baseConstructed = false;
}
RapSheetInfractionsScreen* RapSheetInfractionsScreen::Initialize(volatile unsigned& setupCell) {
    Lifetime state{this, setupCell, Pointer(setupCell)};
    platform::RunWithRuntimeCleanup(ConstructBody, Unwind, &state);
    return this;
}
void RapSheetInfractionsScreen::Destroy() {
    auto& fields = *static_cast<volatile RapSheetInfractionsScreen*>(this);
    fields.base.table = NFS_AT(rdata_0089E624, 0xC);
    fields.infractions.table = NFS_AT(rdata_0089E624);
    ::nfs::frontend::ArrayScrollerMenu::Destroy(this);
}
RapSheetInfractionsScreen* RapSheetInfractionsScreen::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((reinterpret_cast<const volatile unsigned char&>(flags) & 1u) != 0) memory::runtime::Release(this);
    return this;
}
struct RapSheetInfractionsScreen::Allocation {
    void* const& setup;
    RapSheetInfractionsScreen* block = nullptr;
    RapSheetInfractionsScreen* result = nullptr;
    bool credited = false;
};
void RapSheetInfractionsScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (!state.credited) return;
    state.credited = false;
    ::nfs::memory::runtime::Release(state.block);
}
void RapSheetInfractionsScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<RapSheetInfractionsScreen*>(memory::runtime::Allocate(0xE4));
    state.credited = true;
    if (state.block != nullptr) {
        unsigned setup = reinterpret_cast<unsigned>(static_cast<void* const volatile&>(state.setup));
        state.result = state.block->Initialize(setup);
    }
    state.credited = false;
}
RapSheetInfractionsScreen* RapSheetInfractionsScreen::Create(void* const& setupCell) {
    Allocation state{setupCell};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.result;
}
}  // namespace nfs::frontend
