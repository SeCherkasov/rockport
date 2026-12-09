#include "game/frontend/screens/arrayscrollermenu.h"
#include "game/frontend/career/rap_sheet_career_counters_detail.h"
#include "game/frontend/packages/package_manager.h"
#include "game/frontend/career/career_counter_rows.h"

namespace nfs::frontend {
using namespace career_counters_detail;
struct RapSheetCareerCountersScreen::Lifetime {
    RapSheetCareerCountersScreen* screen;
    volatile unsigned& scratch;
    void* setup;
    bool baseConstructed = false;
};
void RapSheetCareerCountersScreen::Unwind(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (!state.baseConstructed) return;
    state.baseConstructed = false;
    ::nfs::frontend::ArrayScrollerMenu::Destroy(state.screen);
}
struct RapSheetCareerCountersScreen::WidgetConstruction {
    CareerCounterWidgetRow* block;
    void* quantity;
    void* category;
    void* cash;
    bool credited = true;
};
void RapSheetCareerCountersScreen::ReleaseWidgetRow(void* payload) {
    auto& state = *static_cast<WidgetConstruction*>(payload);
    if (!state.credited) return;
    state.credited = false;
    ::nfs::memory::runtime::Release(state.block);
}
void RapSheetCareerCountersScreen::ConstructWidgetRow(void* payload) {
    auto& state = *static_cast<WidgetConstruction*>(payload);
    if (state.block != nullptr) {
        Construct_588100(state.block, reinterpret_cast<unsigned>(state.quantity));
        auto& row = *static_cast<volatile CareerCounterWidgetRow*>(state.block);
        row.table = NFS_AT(rdata_0089C2D4, 0x18);
        row.quantity = state.quantity;
        row.category = state.category;
        row.cash = state.cash;
    }
    state.credited = false;
}
void* RapSheetCareerCountersScreen::FindTextWidget(const char* package, unsigned key) {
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
void RapSheetCareerCountersScreen::BuildWidgetRows(volatile unsigned& rowCell) {
    auto& fields = *static_cast<volatile RapSheetCareerCountersScreen*>(this);
    rowCell = 1;
    for (;;) {
        unsigned index = rowCell;
        const char* package = fields.base.packageName;
        unsigned key = str::HashFormatted(Text(NFS_AT(rdata_0089D4E8)), index);
        void* const quantity = FindTextWidget(package, key);
        index = rowCell;
        package = fields.base.packageName;
        key = str::HashFormatted(Text(NFS_AT(rdata_0089D4D8)), index);
        void* const category = FindTextWidget(package, key);
        index = rowCell;
        package = fields.base.packageName;
        key = str::HashFormatted(Text(NFS_AT(rdata_0089D4CC)), index);
        void* const cash = FindTextWidget(package, key);
        auto* const block = static_cast<CareerCounterWidgetRow*>(memory::runtime::Allocate(0x20));
        WidgetConstruction state{block, quantity, category, cash};
        platform::RunWithRuntimeCleanup(ConstructWidgetRow, ReleaseWidgetRow, &state);
        Link_5881f0(&counters, block);
        const unsigned columns = static_cast<unsigned>(fields.counters.columnStride);
        const unsigned count = static_cast<unsigned>(fields.counters.visibleCount);
        const unsigned oldRow = rowCell;
        rowCell = oldRow + 1u;
        if (std::bit_cast<int>(oldRow) >= std::bit_cast<int>(columns * count)) break;
    }
}
void RapSheetCareerCountersScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    ArrayScrollerMenu::Initialize(screen, state.setup, 1, 9, 0);
    auto& fields = *static_cast<volatile RapSheetCareerCountersScreen*>(screen);
    const unsigned columns = static_cast<unsigned>(fields.counters.columnStride);
    const unsigned count = static_cast<unsigned>(fields.counters.visibleCount);
    state.baseConstructed = true;
    fields.base.table = NFS_AT(rdata_0089D4F8, 0xC);
    fields.counters.table = NFS_AT(rdata_0089D4F8);
    if (std::bit_cast<int>(columns * count) > 0) screen->BuildWidgetRows(state.scratch);
    reinterpret_cast<CareerCounterRows*>(screen)->Rebuild();
    state.baseConstructed = false;
}
RapSheetCareerCountersScreen* RapSheetCareerCountersScreen::Initialize(volatile unsigned& setupCell) {
    Lifetime state{this, setupCell, Pointer(setupCell)};
    platform::RunWithRuntimeCleanup(ConstructBody, Unwind, &state);
    return this;
}
void RapSheetCareerCountersScreen::Destroy() {
    auto& fields = *static_cast<volatile RapSheetCareerCountersScreen*>(this);
    fields.base.table = NFS_AT(rdata_0089D4F8, 0xC);
    fields.counters.table = NFS_AT(rdata_0089D4F8);
    ::nfs::frontend::ArrayScrollerMenu::Destroy(this);
}
RapSheetCareerCountersScreen* RapSheetCareerCountersScreen::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((reinterpret_cast<const volatile unsigned char&>(flags) & 1u) != 0) memory::runtime::Release(this);
    return this;
}
struct RapSheetCareerCountersScreen::Allocation {
    void* const& setup;
    RapSheetCareerCountersScreen* block = nullptr;
    RapSheetCareerCountersScreen* result = nullptr;
    bool credited = false;
};
void RapSheetCareerCountersScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (!state.credited) return;
    state.credited = false;
    ::nfs::memory::runtime::Release(state.block);
}
void RapSheetCareerCountersScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<RapSheetCareerCountersScreen*>(memory::runtime::Allocate(0xE0));
    state.credited = true;
    if (state.block != nullptr) {
        unsigned setup = reinterpret_cast<unsigned>(static_cast<void* const volatile&>(state.setup));
        state.result = state.block->Initialize(setup);
    }
    state.credited = false;
}
RapSheetCareerCountersScreen* RapSheetCareerCountersScreen::Create(void* const& setupCell) {
    Allocation state{setupCell};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.result;
}
}  // namespace nfs::frontend
