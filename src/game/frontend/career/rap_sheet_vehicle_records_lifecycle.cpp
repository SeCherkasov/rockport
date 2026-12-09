#include "game/frontend/screens/arrayscrollermenu.h"
#include "game/frontend/career/rap_sheet_vehicle_records_detail.h"
#include "game/frontend/packages/package_manager.h"

namespace nfs::frontend {
using namespace vehicle_records_detail;
struct RapSheetVehicleRecordsScreen::Lifetime {
    RapSheetVehicleRecordsScreen* screen;
    volatile unsigned& scratch;
    void* setup;
    bool baseConstructed = false;
};
void RapSheetVehicleRecordsScreen::Unwind(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (!state.baseConstructed) return;
    state.baseConstructed = false;
    ::nfs::frontend::ArrayScrollerMenu::Destroy(state.screen);
}
struct RapSheetVehicleRecordsScreen::WidgetConstruction {
    VehicleRecordWidgetRow* block;
    void* widgets[7];
    bool credited = true;
};
void RapSheetVehicleRecordsScreen::ReleaseWidgetRow(void* payload) {
    auto& state = *static_cast<WidgetConstruction*>(payload);
    if (!state.credited) return;
    state.credited = false;
    ::nfs::memory::runtime::Release(state.block);
}
void RapSheetVehicleRecordsScreen::ConstructWidgetRow(void* payload) {
    auto& state = *static_cast<WidgetConstruction*>(payload);
    if (state.block != nullptr) {
        Construct_588100(state.block, reinterpret_cast<unsigned>(state.widgets[4]));
        auto& row = *static_cast<volatile VehicleRecordWidgetRow*>(state.block);
        row.vehicle = state.widgets[0];
        row.bounty = state.widgets[1];
        row.table = NFS_AT(rdata_0089C2D4, 8);
        row.fines = state.widgets[2];
        row.unpaidFines = state.widgets[3];
        row.distance = state.widgets[4];
        row.evaded = state.widgets[5];
        row.busted = state.widgets[6];
    }
    state.credited = false;
}
void* RapSheetVehicleRecordsScreen::FindTextWidget(const char* package, unsigned key) {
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
void RapSheetVehicleRecordsScreen::BuildWidgetRows(volatile unsigned& rowCell) {
    auto& fields = *static_cast<volatile RapSheetVehicleRecordsScreen*>(this);
    unsigned row = 0;
    for (;;) {
        // The setup argument becomes the row counter after the first package read.
        const char* package = fields.base.packageName;
        const unsigned next = row + 1u;
        rowCell = next;
        const unsigned key = str::HashFormatted(Text(ColumnFormat(0)), next);
        WidgetConstruction state{};
        state.widgets[0] = FindTextWidget(package, key);
        for (unsigned column = 1; column != 7; ++column) {
            const unsigned index = rowCell;
            package = fields.base.packageName;
            const unsigned columnKey = str::HashFormatted(Text(ColumnFormat(column)), index);
            state.widgets[column] = FindTextWidget(package, columnKey);
        }
        state.block = static_cast<VehicleRecordWidgetRow*>(memory::runtime::Allocate(0x30));
        platform::RunWithRuntimeCleanup(ConstructWidgetRow, ReleaseWidgetRow, &state);
        Link_5881f0(&vehicles, state.block);
        const unsigned columns = static_cast<unsigned>(fields.vehicles.columnStride);
        const unsigned count = static_cast<unsigned>(fields.vehicles.visibleCount);
        row = rowCell;
        if (std::bit_cast<int>(row) >= std::bit_cast<int>(columns * count)) break;
    }
}
void RapSheetVehicleRecordsScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    ArrayScrollerMenu::Initialize(screen, state.setup, 1, 2, 0);
    auto& fields = *static_cast<volatile RapSheetVehicleRecordsScreen*>(screen);
    const unsigned columns = static_cast<unsigned>(fields.vehicles.columnStride);
    const unsigned count = static_cast<unsigned>(fields.vehicles.visibleCount);
    state.baseConstructed = true;
    fields.base.table = NFS_AT(rdata_0089E650, 0xC);
    fields.vehicles.table = NFS_AT(rdata_0089E650);
    if (std::bit_cast<int>(columns * count) > 0) screen->BuildWidgetRows(state.scratch);
    screen->RebuildRows();
    state.baseConstructed = false;
}
RapSheetVehicleRecordsScreen* RapSheetVehicleRecordsScreen::Initialize(volatile unsigned& setupCell) {
    Lifetime state{this, setupCell, Pointer(setupCell)};
    platform::RunWithRuntimeCleanup(ConstructBody, Unwind, &state);
    return this;
}
void RapSheetVehicleRecordsScreen::Destroy() {
    auto& fields = *static_cast<volatile RapSheetVehicleRecordsScreen*>(this);
    fields.base.table = NFS_AT(rdata_0089E650, 0xC);
    fields.vehicles.table = NFS_AT(rdata_0089E650);
    ::nfs::frontend::ArrayScrollerMenu::Destroy(this);
}
RapSheetVehicleRecordsScreen* RapSheetVehicleRecordsScreen::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((reinterpret_cast<const volatile unsigned char&>(flags) & 1u) != 0) memory::runtime::Release(this);
    return this;
}
struct RapSheetVehicleRecordsScreen::Allocation {
    void* const& setup;
    RapSheetVehicleRecordsScreen* block = nullptr;
    RapSheetVehicleRecordsScreen* result = nullptr;
    bool credited = false;
};
void RapSheetVehicleRecordsScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (!state.credited) return;
    state.credited = false;
    ::nfs::memory::runtime::Release(state.block);
}
void RapSheetVehicleRecordsScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<RapSheetVehicleRecordsScreen*>(memory::runtime::Allocate(0xE0));
    state.credited = true;
    if (state.block != nullptr) {
        unsigned setup = reinterpret_cast<unsigned>(static_cast<void* const volatile&>(state.setup));
        state.result = state.block->Initialize(setup);
    }
    state.credited = false;
}
RapSheetVehicleRecordsScreen* RapSheetVehicleRecordsScreen::Create(void* const& setupCell) {
    Allocation state{setupCell};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.result;
}
}  // namespace nfs::frontend
