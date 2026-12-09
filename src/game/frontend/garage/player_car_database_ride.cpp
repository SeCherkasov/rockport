#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/garage/car_render_record_index.h"
#include "game/frontend/legacy/rideinfo.h"
#include "game/frontend/garage/player_car_database_records.h"

#include "core/hook.h"
#include "core/opaque.h"

namespace nfs::frontend {
void NFS_THISCALL Fill_56f2b0(void*, void*);

namespace {
constexpr unsigned RecordCount = 200;
constexpr unsigned WideRowCount = 75;
constexpr unsigned WideRowsOffset = 0xfa0;
using ReadHandle = unsigned NFS_THISCALL(void*);

PlayerCarRecord* FindRideRecord(FEPlayerCarDB* database, unsigned key) {
    auto* const records = reinterpret_cast<PlayerCarRecord*>(database->pad_0);
    for (unsigned index = 0; index < RecordCount; ++index) {
        if (static_cast<volatile PlayerCarRecord*>(records + index)->key == key)
            return records + index;
    }
    return nullptr;
}

void* InitializeSelectedRide(PlayerCarRecord* record,
                             void* const volatile& destination) {
    // Keep the record even on a miss, as the native handle boundary does.
    const unsigned handle = FindCarRenderRecordIndex(Opaque(record));
    void* const ride = destination; // Native59110E: original S12, after LookupHandle.
    RideInfo::Initialize(static_cast<RideInfo*>(ride), handle, 0, 0, 0);
    return ride;
}

PlayerCarWideRow* SelectedCustomization(FEPlayerCarDB* database,
                                        PlayerCarRecord* record) {
    // Construction may change the record: read the row selector afterwards.
    const unsigned char index = static_cast<volatile PlayerCarRecord*>(record)->wideIndex;
    if (index > WideRowCount) return nullptr; // Native permits the extra row75.
    const unsigned address = reinterpret_cast<unsigned>(database) +
        WideRowsOffset + static_cast<unsigned>(index) * sizeof(PlayerCarWideRow);
    return reinterpret_cast<PlayerCarWideRow*>(address); // Native DWORD address wrap.
}

void ApplySelectedRide(FEPlayerCarDB* database, PlayerCarRecord* record, void* ride) {
    PlayerCarWideRow* const customization = SelectedCustomization(database, record);
    if (customization != nullptr) {
        Fill_56f2b0(customization, ride);
        return;
    }
    auto* const rideInfo = static_cast<RideInfo*>(ride);
    RideInfo::SetRandomPaint(rideInfo);
    RideInfo::ApplyDefaultParts(rideInfo);
}
} // namespace

void FEPlayerCarDB::BuildRideBorrowed(FEPlayerCarDB* self, unsigned key,
                                     void* const volatile& destination) {
    PlayerCarRecord* const record = FindRideRecord(self, key);
    void* const ride = InitializeSelectedRide(record, destination);
    ApplySelectedRide(self, record, ride);
}

// Whole5910E0..59115B: thiscall3/formal void/RET12, no own EH or x87.
// The early key and late public destination are retained; no private-home copy.
void NFS_THISCALL FEPlayerCarDB::BuildRideForPlayer(
        FEPlayerCarDB*, unsigned, unsigned, void*) {
    asm volatile("movl 4(%%esp),%%edx\n\tleal 12(%%esp),%%eax\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c0\n\taddl $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret $12"
                 :: "i"(&BuildRideBorrowed) : "memory");
}
} // namespace nfs::frontend

NFS_BIND_CODE(0x005910e0, nfs::frontend::FEPlayerCarDB::BuildRideForPlayer);
NFS_DIAGNOSTIC_CODE(0x005910e0, nfs::frontend::FEPlayerCarDB::BuildRideForPlayer);
