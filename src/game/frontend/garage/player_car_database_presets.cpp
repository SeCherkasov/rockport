#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/garage/player_car_database_records.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/attrib/vehicle/junkman_slot_operations.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "platform/runtime_cleanup.h"

namespace nfs { unsigned HashStringLower(const char*); }
namespace nfs::str { unsigned HashUpperUnsigned(const char*); }
namespace nfs::world { void* FindPresetCar_748130(unsigned); }
namespace nfs::frontend {
void StepToParentIfOwned_66b900(void*);
namespace {
using BindName = void* NFS_THISCALL(void*, unsigned, unsigned, void*);
using HandToRow = void NFS_THISCALL(void*, void*);

struct PresetCreation {
    FEPlayerCarDB* database;
    const char* name;
    volatile unsigned* nameThenKey;
    attrib::CollectionHandle source;
    attrib::CollectionHandle named;
    attrib::CollectionHandle work;
    volatile int state = -1;
    PlayerCarRecord* result = nullptr;

    static volatile PlayerCarRecord& Published(PlayerCarRecord* record) { return *record; }
    void ReleaseSource() {
        state = -1; // Normal native disarms before calling the normal release.
        attrib::HandleRelease(&source);
    }
    static void Unwind(void* payload) {
        auto& creation = *static_cast<PresetCreation*>(payload);
        // FuncInfo8D49CC/map8D49B4: each own credit is disarmed before action.
        while (creation.state >= 0) {
            const int credit = creation.state;
            creation.state = credit - 1;
            if (credit == 2) ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(&creation.work));
            else if (credit == 1) ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(&creation.named));
            else ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(&creation.source));
        }
    }

    void* ResolvePreset() {
        const unsigned key = str::HashUpperUnsigned(name);
        *nameThenKey = key; // Native590A48 publishes hash into actual original S4.
        void* const preset = world::FindPresetCar_748130(key);
        const unsigned collection = *reinterpret_cast<const volatile unsigned*>(
            static_cast<unsigned char*>(preset) + 0x50); // Native does not guard preset.
        attrib::CollectionHandle::BindPhysicsVehicle(&source, collection);
        return preset;
    }

    PlayerCarRecord* ReserveRecord() {
        unsigned index = 0;
        for (; index < 200; ++index) {
            const unsigned address = reinterpret_cast<unsigned>(database) +
                index * sizeof(PlayerCarRecord);
            if (Published(reinterpret_cast<PlayerCarRecord*>(address)).key == 0xffffffffu)
                break;
        }
        if (index == 200) return nullptr;
        const unsigned address = reinterpret_cast<unsigned>(database) +
            index * sizeof(PlayerCarRecord);
        PlayerCarRecord* const record = reinterpret_cast<PlayerCarRecord*>(address);
        record->RefreshFlags();
        Published(record).key = index; // Native keeps this store before null branch.
        if (Opaque(record) == nullptr) return nullptr;
        Published(record).key = *nameThenKey; // Native590AED: fresh S4 after RefreshFlags.
        return record;
    }

    void ApplyNamedParts(void* preset, PlayerCarWideRow* row) {
        const unsigned key = HashStringLower(reinterpret_cast<const char*>(
            static_cast<unsigned char*>(preset) + 0x28));
        CodeAt<BindName>(0x00580600u)(&named, key, 0, nullptr);
        const bool hasNamed = static_cast<volatile attrib::CollectionHandle*>(&named)->collection != nullptr;
        state = 1; // Native arms after reading the resulting collection.
        if (!hasNamed) return;
        attrib::CollectionHandle::CopyPhysicsVehicle(&work, &source);
        state = 2;
        if (attrib::JunkmanSlotOperations::TransferCapped(&work, &named))
            CodeAt<HandToRow>(0x0056f230u)(row, &work);
        StepToParentIfOwned_66b900(&work);
        state = 1;
        attrib::HandleRelease(&work);
    }

    static void Create(void* payload) {
        auto& creation = *static_cast<PresetCreation*>(payload);
        void* const preset = creation.ResolvePreset();
        const bool hasSource = static_cast<volatile attrib::CollectionHandle*>(&creation.source)->collection != nullptr;
        creation.state = 0; // Native590A67 read precedes state0 publication590A6B.
        if (!hasSource) { creation.ReleaseSource(); return; }
        PlayerCarRecord* const record = creation.ReserveRecord();
        if (record == nullptr) { creation.ReleaseSource(); return; }
        PlayerCarWideRow* const row = creation.database->ClaimWideRow();
        if (row == nullptr) {
            Published(record).key = 0xffffffffu;
            creation.ReleaseSource();
            return;
        }
        const unsigned char rowIndex = static_cast<volatile PlayerCarWideRow*>(row)->index;
        const unsigned recordKey = Published(record).key; // Held before selector publication.
        Published(record).wideIndex = rowIndex;
        creation.database->PublishRecord(recordKey, preset);
        creation.ApplyNamedParts(preset, row);
        Published(record).mask = 0x000f0010u;
        creation.state = 0;
        attrib::HandleRelease(&creation.named);
        creation.ReleaseSource();
        creation.result = record;
    }
};
} // namespace

PlayerCarRecord* FEPlayerCarDB::CreatePresetBorrowed(
        FEPlayerCarDB* self, volatile unsigned& nameThenKey) {
    PresetCreation creation;
    creation.database = self;
    creation.name = reinterpret_cast<const char*>(nameThenKey);
    creation.nameThenKey = &nameThenKey;
    platform::RunWithRuntimeCleanup(PresetCreation::Create, PresetCreation::Unwind, &creation);
    return creation.result;
}

// Whole590A20..590BCF: thiscall1, full pointer/null EAX, RET4.
// Only original public S4 is borrowed; no private saved-home or frame identity.
PlayerCarRecord* NFS_THISCALL FEPlayerCarDB::CreatePresetCar(FEPlayerCarDB*, const char*) {
    asm volatile("leal 4(%%esp),%%eax\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c0\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&CreatePresetBorrowed) : "memory");
}
} // namespace nfs::frontend

NFS_BIND_CODE(0x00590a20, nfs::frontend::FEPlayerCarDB::CreatePresetCar);
NFS_DIAGNOSTIC_CODE(0x00590a20, nfs::frontend::FEPlayerCarDB::CreatePresetCar);
