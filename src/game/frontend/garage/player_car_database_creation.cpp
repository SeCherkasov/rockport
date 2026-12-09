#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/garage/car_render_record_index.h"
#include "game/frontend/legacy/rideinfo.h"
#include "game/frontend/garage/player_car_database_records.h"

#include "core/hook.h"
#include "core/opaque.h"

namespace nfs::frontend {
void NFS_THISCALL FECustomizationRecord_WriteRideIntoRecord(void*, void*);

namespace {
constexpr unsigned RecordCount = 200;
constexpr unsigned FreeRecord = 0xffffffffu;
using ReadHandle = unsigned NFS_THISCALL(void*);

PlayerCarRecord* RecordAt(FEPlayerCarDB* database, unsigned index) {
    const unsigned address = reinterpret_cast<unsigned>(database) +
        index * sizeof(PlayerCarRecord);
    return reinterpret_cast<PlayerCarRecord*>(address);
}
volatile PlayerCarRecord& Published(PlayerCarRecord* record) { return *record; }

unsigned FindRecordIndex(FEPlayerCarDB* database, unsigned key) {
    for (unsigned index = 0; index < RecordCount; ++index)
        if (Published(RecordAt(database, index)).key == key) return index;
    return RecordCount;
}

void CopyRecordPayload(PlayerCarRecord* destination, PlayerCarRecord* source) {
    // RefreshFlags may alter source when cloning a free record into itself.
    Published(destination).unk_04 = Published(source).unk_04;
    Published(destination).unk_08 = Published(source).unk_08;
    Published(destination).mask = Published(source).mask;
}

void PublishCustomization(PlayerCarRecord* record, PlayerCarWideRow* customization,
                          const volatile unsigned& tag) {
    const unsigned inherited = Published(record).mask; // Native590C88.
    const unsigned char index = static_cast<volatile PlayerCarWideRow*>(customization)->index;
    const unsigned requested = tag; // Original S8, after ClaimWideRow and these reads.
    Published(record).wideIndex = index;
    Published(record).mask = (inherited & 0xffff0000u) | requested;
}

void BuildCustomization(PlayerCarRecord* record, PlayerCarWideRow* customization) {
    // One shared provider buffer, not a second RideInfo layout or frame mirror.
    alignas(16) unsigned char ride[0x310];
    RideInfo::Initialize(reinterpret_cast<RideInfo*>(ride), FreeRecord, 0, 0, 0);
    const unsigned handle = FindCarRenderRecordIndex(record);
    RideInfo::Initialize(reinterpret_cast<RideInfo*>(ride), handle, 0, 0, 0);
    RideInfo::SetRandomPaint(reinterpret_cast<RideInfo*>(ride));
    RideInfo::ApplyDefaultParts(reinterpret_cast<RideInfo*>(ride));
    FECustomizationRecord_WriteRideIntoRecord(customization, ride);
}
} // namespace

PlayerCarRecord* FEPlayerCarDB::CreateCarBorrowed(
        FEPlayerCarDB* self, unsigned key, const volatile unsigned& tag) {
    const unsigned sourceIndex = FindRecordIndex(self, key);
    if (sourceIndex == RecordCount) return nullptr;
    PlayerCarRecord* const source = Opaque(RecordAt(self, sourceIndex));
    if (source == nullptr) return nullptr;

    const unsigned destinationIndex = FindRecordIndex(self, FreeRecord);
    if (destinationIndex == RecordCount) return nullptr;
    PlayerCarRecord* const destination = RecordAt(self, destinationIndex);
    destination->RefreshFlags();
    Published(destination).key = destinationIndex;
    // Native590C4E..52 checks the held address but publishes key before branching.
    if (Opaque(destination) == nullptr) return nullptr;
    CopyRecordPayload(destination, source);

    PlayerCarWideRow* const customization = self->ClaimWideRow();
    if (customization == nullptr) {
        Published(destination).key = FreeRecord; // Sole native rollback publication.
        return nullptr;
    }
    PublishCustomization(destination, customization, tag);
    BuildCustomization(destination, customization);
    return destination; // Held slot, even if the providers changed its contents.
}

// Whole590BD0..590CF9: earlyS4 key, lateS8 tag, full pointer EAX/RET8.
// Own native has no EH credit; only original public S8 is borrowed.
PlayerCarRecord* NFS_THISCALL FEPlayerCarDB::CreateCar(FEPlayerCarDB*, unsigned, unsigned) {
    asm volatile("movl 4(%%esp),%%edx\n\tleal 8(%%esp),%%eax\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c0\n\taddl $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret $8"
                 :: "i"(&CreateCarBorrowed) : "memory");
}
} // namespace nfs::frontend

NFS_BIND_CODE(0x00590bd0, nfs::frontend::FEPlayerCarDB::CreateCar);
NFS_DIAGNOSTIC_CODE(0x00590bd0, nfs::frontend::FEPlayerCarDB::CreateCar);
