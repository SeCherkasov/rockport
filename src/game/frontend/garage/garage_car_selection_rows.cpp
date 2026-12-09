#include "game/frontend/packages/fepackage.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/widgets/array_scroller.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/garage/garage_car_selection_detail.h"

namespace nfs::frontend {
using namespace garage_car_detail;

struct GarageCarSelectionScreen::RowConstruction {
    void* record;
    void* widget;
    void* block = nullptr;
    void* result = nullptr;
    bool empty;
    bool icon;
    bool armed = false;
};

void GarageCarSelectionScreen::ConstructRow(void* payload) {
    auto& state = *static_cast<RowConstruction*>(payload);
    state.block = memory::runtime::Allocate(state.icon ? 0x14 : 0x1c);
    state.armed = true;
    if (state.block != nullptr) {
        if (state.icon) {
            state.result = Construct_588120(state.block, state.widget);
        } else if (state.empty) {
            Construct_5881c0(state.block, reinterpret_cast<void*>(0x91d3a6bau),
                            reinterpret_cast<void*>(0x29ae0714u));
            At<unsigned>(state.block, 0) = NFS_AT(rdata_008B7A90, 0x10);
            At<unsigned>(state.block, 0x18) = 0xffffffffu;
            state.result = state.block;
        } else {
            const unsigned identity = At<unsigned>(state.record, 0);
            const unsigned second = NameHash_591160(state.record);
            const unsigned first = MakerLogo_591330(state.record);
            Construct_5881c0(state.block, reinterpret_cast<void*>(first),
                            reinterpret_cast<void*>(second));
            At<unsigned>(state.block, 0x18) = identity;
            At<unsigned>(state.block, 0) = NFS_AT(rdata_008B7A90, 0x10);
            state.result = state.block;
        }
    }
    // The native placement credit ends before the list takes the row.
    state.armed = false;
}

void GarageCarSelectionScreen::ReleaseRow(void* payload) {
    auto& state = *static_cast<RowConstruction*>(payload);
    if (!state.armed)
        return;
    state.armed = false;
    ::nfs::memory::runtime::Release(state.block);
}

void* GarageCarSelectionScreen::MakeRow(void* record, bool empty) {
    RowConstruction state{record, nullptr, nullptr, nullptr, empty, false};
    platform::RunWithRuntimeCleanup(ConstructRow, ReleaseRow, &state);
    return state.result;
}

void GarageCarSelectionScreen::BindPerformanceBars() {
    void* package = Package(this);
    auto* bind = View(this)->acceleration.Dispatch().bindAndConfigure;
    bind(&acceleration, reinterpret_cast<unsigned>(package), NFS_AT(rdata_0089B310),
         0, 0x3f800000u, 0, 0, 0, 0x43200000u);
    package = Package(this);
    bind = View(this)->topSpeed.Dispatch().bindAndConfigure;
    bind(&topSpeed, reinterpret_cast<unsigned>(package), NFS_AT(rdata_0089B304),
         0, 0x3f800000u, 0, 0, 0, 0x43200000u);
    package = Package(this);
    bind = View(this)->handling.Dispatch().bindAndConfigure;
    bind(&handling, reinterpret_cast<unsigned>(package), NFS_AT(rdata_0089B2F8),
         0, 0x3f800000u, 0, 0, 0, 0x43200000u);
}

void GarageCarSelectionScreen::BuildIcons() {
    int count = WrappedProduct(View(this)->cars.visibleCount,
                               View(this)->cars.columnStride);
    if (count > 0) {
        unsigned index = 0;
        do {
            void* const package = Package(this);
            ++index;
            const unsigned key = str::HashFormatted(
                reinterpret_cast<const char*>(NFS_AT(rdata_008B7F44)), index);
            void* const widget = FEPackage::FindCurrentObjectByHash(
                static_cast<const char*>(package), key, FEObjectKind::Image);
            RowConstruction state{nullptr, widget, nullptr, nullptr, false, true};
            platform::RunWithRuntimeCleanup(ConstructRow, ReleaseRow, &state);
            Link_5881f0(&cars, state.result);
            count = WrappedProduct(View(this)->cars.visibleCount,
                                   View(this)->cars.columnStride);
        } while (std::bit_cast<int>(index) < count);
    }
    View(this)->cars.languageHash = 0xb271b295u;
    RebuildCars();
    BindPerformanceBars();
    FinishRows(this);
}

void GarageCarSelectionScreen::ResetGaragePreview() {
    void* const field = FieldOfNamed_591e90(
        reinterpret_cast<const char*>(NFS_AT(rdata_0089B2C8)));
    void* const preview = At<void*>(field, 0x34);
    if (preview != nullptr)
        At<unsigned>(preview, 0x574) = 0;
}

void GarageCarSelectionScreen::RebuildCars() {
    cars.ClearData();
    void* const table = CarTable();
    int selected = 0;
    int placed = 0;
    for (int slot = 0; slot < 200; ++slot) {
        void* const record = RecordAt_56ecf0(table, slot);
        if (At<unsigned>(record, 0) == 0xffffffffu)
            continue;
        if ((BothHalves_56f180(record, FEPlayerCarDB::CustomCarTag) & 0xffu) == 0)
            continue;
        void* const row = MakeRow(record, false);
        cars.AppendDatum(row);
        void* const current = RecordAt_56dbe0(Profile(), 0xb);
        if (At<unsigned>(current, 0x10) == At<unsigned>(record, 0))
            selected = placed;
        ++placed;
    }
    const int count = static_cast<const FEPlayerCarDB*>(CarTable())->CountCustomCars();
    if (count < 20 && AnyFree_56ed30(CarTable()) && AnyFree_56ed10(CarTable())) {
        void* const row = MakeRow(nullptr, true);
        cars.AppendDatum(row);
    }
    cars.ScrollToIndex(selected);
    ResetGaragePreview();
    PublishSelection();
}

} // namespace nfs::frontend
