#include "game/frontend/language/package_text.h"
#include "game/frontend/widgets/array_scroller.h"
#include "game/frontend/career/rap_sheet_vehicle_records_detail.h"
#include "game/frontend/legacy/feplayercardb.h"

namespace nfs::frontend {
using namespace vehicle_records_detail;
namespace {
struct __attribute__((may_alias)) CarSlot {
    unsigned key;
    unsigned char unk_04[0xD];
    unsigned char careerRecord;
};
static_assert(offsetof(CarSlot, careerRecord) == 0x11);
struct __attribute__((may_alias)) PursuitRecord {
    unsigned unk_00;
    unsigned char impounded;
    unsigned char unk_05[0xB];
    unsigned bounty;
    unsigned short evaded;
    unsigned short busted;
};
static_assert(offsetof(PursuitRecord, bounty) == 0x10);
static_assert(sizeof(PursuitRecord) == 0x18);
constexpr unsigned kImpounded = 0x35E4E01Fu;
constexpr unsigned kNotBusted = 0xD3EFE2E5u;
constexpr unsigned kBusted = 0x2089554Cu;
}
struct RapSheetVehicleRecordsScreen::ValueConstruction {
    VehicleRecordValueRow* block;
    unsigned name;
    unsigned status;
    unsigned bounty;
    unsigned fines;
    unsigned unpaidFines;
    unsigned evaded;
    unsigned busted;
    bool credited = true;
};
void RapSheetVehicleRecordsScreen::ReleaseValueRow(void* payload) {
    auto& state = *static_cast<ValueConstruction*>(payload);
    if (!state.credited) return;
    state.credited = false;
    ::nfs::memory::runtime::Release(state.block);
}
void RapSheetVehicleRecordsScreen::ConstructValueRow(void* payload) {
    auto& state = *static_cast<ValueConstruction*>(payload);
    if (state.block != nullptr) {
        Construct_5881c0(state.block, nullptr, nullptr);
        auto& row = *static_cast<volatile VehicleRecordValueRow*>(state.block);
        row.vehicleNameHash = state.name;
        row.bounty = state.bounty;
        row.table = NFS_AT(rdata_0089C2D4);
        row.statusHash = state.status;
        row.fines = state.fines;
        row.unpaidFines = static_cast<unsigned short>(state.unpaidFines);
        row.evaded = state.evaded;
        row.busted = state.busted;
    }
    state.credited = false;
}
void RapSheetVehicleRecordsScreen::ClearUnusedRows(unsigned count) {
    auto& fields = *static_cast<volatile RapSheetVehicleRecordsScreen*>(this);
    unsigned visible = static_cast<unsigned>(fields.vehicles.visibleCount);
    unsigned columns = static_cast<unsigned>(fields.vehicles.columnStride);
    if (std::bit_cast<int>(count) >= std::bit_cast<int>(visible * columns)) return;
    unsigned row = count + 1u;
    for (;;) {
        const char* package = fields.base.packageName;
        const char* emptyVehicle = Text(FindOrFallback(0x73AF0386u));
        const unsigned vehicleKey = str::HashFormatted(Text(ColumnFormat(0)), row);
        FormatPackageText(const_cast<char*>(package), vehicleKey, emptyVehicle);
        for (unsigned column = 1; column != 7; ++column) {
            package = fields.base.packageName;
            const unsigned key = str::HashFormatted(Text(ColumnFormat(column)), row);
            FormatPackageText(const_cast<char*>(package), key, Text(NFS_AT(sharedZeroSentinel)));
        }
        visible = static_cast<unsigned>(fields.vehicles.visibleCount);
        columns = static_cast<unsigned>(fields.vehicles.columnStride);
        const unsigned previous = row;
        row += 1u;
        if (std::bit_cast<int>(previous) >= std::bit_cast<int>(visible * columns)) break;
    }
}
void RapSheetVehicleRecordsScreen::RebuildRows() {
    vehicles.ClearData();
    void* const profile = At<void*>(Global<void*>(NFS_AT(bss_0091CF90)), 0x10);
    void* const table = Field(profile, 0x414);
    unsigned count = 0;
    for (int index = 0; index != 200; ++index) {
        auto* const slot = static_cast<volatile CarSlot*>(RecordAt_56ecf0(table, index));
        if (slot->key == 0xFFFFFFFFu) continue;
        if ((BothHalves_56f180(const_cast<CarSlot*>(slot), 0x000F0002u) & 0xFFu) == 0) continue;
        auto* const record = static_cast<volatile PursuitRecord*>(RecordAt_56f120(table, slot->careerRecord));
        if (record == nullptr) continue;
        const unsigned name = NameHash_591160(const_cast<CarSlot*>(slot));
        const unsigned bounty = record->bounty;
        const unsigned fines = WeighInfractions_581cb0(Field(const_cast<PursuitRecord*>(record), 0x18));
        const unsigned unpaid = static_cast<FEPlayerCarDB*>(table)->SumForKey(slot->key, 1);
        const unsigned evaded = record->evaded;
        const unsigned busted = record->busted;
        const unsigned status = record->impounded != 0 ? kImpounded : (busted == 0 ? kNotBusted : kBusted);
        auto* const block = static_cast<VehicleRecordValueRow*>(memory::runtime::Allocate(0x34));
        ValueConstruction state{block, name, status, bounty, fines, unpaid, evaded, busted};
        platform::RunWithRuntimeCleanup(ConstructValueRow, ReleaseValueRow, &state);
        vehicles.AppendDatum(block);
        count += 1u;
    }
    ClearUnusedRows(count);
    vehicles.ScrollToIndex(0);
    const unsigned tableAddress = static_cast<volatile RapSheetVehicleRecordsScreen*>(this)->vehicles.table;
    auto* const refresh = reinterpret_cast<void NFS_THISCALL(*)(void*)>(At<unsigned>(Pointer(tableAddress), 8));
    refresh(&vehicles);
}
}  // namespace nfs::frontend
