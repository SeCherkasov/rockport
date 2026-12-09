#include "game/frontend/screens/arrayscrollermenu.h"
#include "game/frontend/career/rap_sheet_rankings_detail.h"
#include "game/frontend/packages/package_manager.h"

namespace nfs::frontend {
using namespace rankings_detail;
struct RapSheetRankingsScreen::Lifetime {
    RapSheetRankingsScreen* screen;
    volatile unsigned& scratch;
    void* setup;
    int credit = -1;
};
void RapSheetRankingsScreen::Unwind(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.credit == 0) {
        state.credit = -1;
        ::nfs::frontend::ArrayScrollerMenu::Destroy(state.screen);
    }
}
struct RapSheetRankingsScreen::WidgetConstruction {
    RankingWidgetRow* block;
    void* rank;
    void* player;
    void* vehicle;
    void* time;
    bool numeric;
    bool credited = true;
};
void RapSheetRankingsScreen::ReleaseWidgetRow(void* payload) {
    auto& state = *static_cast<WidgetConstruction*>(payload);
    if (!state.credited) return;
    state.credited = false;
    ReleasePlacement(state.block);
}
void RapSheetRankingsScreen::ConstructWidgetRow(void* payload) {
    auto& state = *static_cast<WidgetConstruction*>(payload);
    if (state.block != nullptr) {
        Construct_588100(state.block, reinterpret_cast<unsigned>(state.rank));
        auto& row = *static_cast<volatile RankingWidgetRow*>(state.block);
        if (state.numeric) row.table = NFS_AT(rdata_0089C308, 8);
        row.rank = state.rank;
        row.player = state.player;
        row.vehicle = state.vehicle;
        row.time = state.time;
        if (!state.numeric) row.table = NFS_AT(rdata_0089C308, 0x10);
    }
    state.credited = false;
}
void* RapSheetRankingsScreen::FindWidget(const char* package, unsigned key) {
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
void RapSheetRankingsScreen::BuildWidgetRows(volatile unsigned& rowCell) {
    auto& fields = *static_cast<volatile RapSheetRankingsScreen*>(this);
    rowCell = 1;
    for (;;) {
        unsigned index = rowCell;
        const char* package = fields.base.packageName;
        unsigned key = str::HashFormatted(Text(NFS_AT(rdata_0089E0B0)), index);
        void* const rank = FindWidget(package, key);
        index = rowCell;
        package = fields.base.packageName;
        key = str::HashFormatted(Text(NFS_AT(rdata_0089E6D4)), index);
        void* const player = FindWidget(package, key);
        index = rowCell;
        package = fields.base.packageName;
        key = str::HashFormatted(Text(NFS_AT(rdata_0089E6C8)), index);
        void* const vehicle = FindWidget(package, key);
        index = rowCell;
        package = fields.base.packageName;
        key = str::HashFormatted(Text(NFS_AT(rdata_0089E6C0)), index);
        void* const time = FindWidget(package, key);
        const bool numeric = fields.statistic != 0;
        auto* const block = static_cast<RankingWidgetRow*>(memory::runtime::Allocate(0x24));
        WidgetConstruction state{block, rank, player, vehicle, time, numeric};
        platform::RunWithRuntimeCleanup(ConstructWidgetRow, ReleaseWidgetRow, &state);
        Link_5881f0(&rankings, block);
        const unsigned freshColumns = static_cast<unsigned>(fields.rankings.columnStride);
        const unsigned freshCount = static_cast<unsigned>(fields.rankings.visibleCount);
        const unsigned oldRow = rowCell;
        rowCell = oldRow + 1u;
        if (std::bit_cast<int>(oldRow) >= std::bit_cast<int>(freshColumns * freshCount)) break;
    }
}
void RapSheetRankingsScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    void* setup = state.setup;
    asm volatile("" : "+S"(setup) : : "memory");
    ArrayScrollerMenu::Initialize(screen, setup, 1, 10, 0);
    state.credit = 0;
    auto& fields = *static_cast<volatile RapSheetRankingsScreen*>(screen);
    // Native holds the stride before publishing the derived table views.
    const unsigned columns = static_cast<unsigned>(fields.rankings.columnStride);
    fields.base.table = NFS_AT(rdata_0089E6E4, 0xC);
    fields.rankings.table = NFS_AT(rdata_0089E6E4);
    asm volatile("" : "+S"(setup) : : "memory");
    fields.statistic = At<unsigned>(setup, 8);
    const unsigned count = static_cast<unsigned>(fields.rankings.visibleCount);
    fields.playerRank = 16;
    // Use the native initial product even if either field aliases setup.
    if (std::bit_cast<int>(columns * count) > 0) screen->BuildWidgetRows(state.scratch);
    screen->RebuildRows();
    state.credit = -1;
}
RapSheetRankingsScreen* RapSheetRankingsScreen::Initialize(volatile unsigned& setupCell) {
    Lifetime state{this, setupCell, Pointer(setupCell)};
    platform::RunWithRuntimeCleanup(ConstructBody, Unwind, &state);
    return this;
}
void RapSheetRankingsScreen::Destroy() {
    auto& fields = *static_cast<volatile RapSheetRankingsScreen*>(this);
    fields.base.table = NFS_AT(rdata_0089E6E4, 0xC);
    fields.rankings.table = NFS_AT(rdata_0089E6E4);
    ::nfs::frontend::ArrayScrollerMenu::Destroy(this);
}
RapSheetRankingsScreen* RapSheetRankingsScreen::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((reinterpret_cast<const volatile unsigned char&>(flags) & 1u) != 0) memory::runtime::Release(this);
    return this;
}
struct RapSheetRankingsScreen::Allocation {
    void* const& setup;
    RapSheetRankingsScreen* block = nullptr;
    RapSheetRankingsScreen* result = nullptr;
    bool credited = false;
};
void RapSheetRankingsScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (!state.credited) return;
    state.credited = false;
    ReleasePlacement(state.block);
}
void RapSheetRankingsScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<RapSheetRankingsScreen*>(memory::runtime::Allocate(0xE8));
    state.credited = true;
    if (state.block != nullptr) {
        unsigned setup = reinterpret_cast<unsigned>(static_cast<void* const volatile&>(state.setup));
        state.result = state.block->Initialize(setup);
    }
    state.credited = false;
}
RapSheetRankingsScreen* RapSheetRankingsScreen::Create(void* const& setupCell) {
    Allocation state{setupCell};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.result;
}
}  // namespace nfs::frontend
