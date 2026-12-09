#pragma once

#include "game/frontend/screens/base_screen.h"
#include "game/frontend/widgets/array_scroller.h"

namespace nfs::frontend {
struct __attribute__((may_alias)) VehicleRecordWidgetRow {
    unsigned table;
    unsigned char unk_04[0x10];
    void* vehicle;
    void* bounty;
    void* fines;
    void* unpaidFines;
    void* distance;
    void* evaded;
    void* busted;
};
static_assert(sizeof(VehicleRecordWidgetRow) == 0x30);
static_assert(offsetof(VehicleRecordWidgetRow, vehicle) == 0x14);
struct __attribute__((may_alias)) VehicleRecordValueRow {
    unsigned table;
    unsigned char unk_04[0x14];
    unsigned vehicleNameHash;
    unsigned statusHash;
    unsigned bounty;
    unsigned fines;
    unsigned unpaidFines;
    unsigned evaded;
    unsigned busted;
};
static_assert(sizeof(VehicleRecordValueRow) == 0x34);
static_assert(offsetof(VehicleRecordValueRow, vehicleNameHash) == 0x18);

// Factory 0x5710E0 allocates 0xE0 bytes; the list table is at +0x2C.
struct __attribute__((may_alias)) RapSheetVehicleRecordsScreen {
    BaseScreen base;
    ArrayScroller vehicles;

    RapSheetVehicleRecordsScreen* Initialize(volatile unsigned& setupCell);
    void Destroy();
    RapSheetVehicleRecordsScreen* Delete(const volatile unsigned& flags);
    static RapSheetVehicleRecordsScreen* Create(void* const& setupCell);
    void RebuildRows();
    void HandleMessage(volatile unsigned& message, volatile unsigned& first,
                       volatile unsigned& second, volatile unsigned& third);

private:
    struct Lifetime;
    struct WidgetConstruction;
    struct ValueConstruction;
    struct Allocation;
    static void ConstructBody(void*);
    static void Unwind(void*);
    static void ConstructWidgetRow(void*);
    static void ReleaseWidgetRow(void*);
    static void ConstructValueRow(void*);
    static void ReleaseValueRow(void*);
    static void AllocateBody(void*);
    static void ReleaseAllocation(void*);
    void BuildWidgetRows(volatile unsigned& rowCell);
    void ClearUnusedRows(unsigned count);
    void* FindTextWidget(const char* package, unsigned key);
};
static_assert(sizeof(RapSheetVehicleRecordsScreen) == 0xE0);
static_assert(offsetof(RapSheetVehicleRecordsScreen, vehicles) == 0x2C);
}  // namespace nfs::frontend
