#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/garage/player_car_database_records.h"
#include "core/hook.h"

namespace nfs::frontend {
PlayerCarRecord* NFS_THISCALL FEPlayerCarDB::LookupRecord(
        const FEPlayerCarDB* self, unsigned key) {
    for (unsigned index = 0; index < 200; ++index) {
        const unsigned address = reinterpret_cast<unsigned>(self) +
            index * sizeof(PlayerCarRecord);
        auto* const record = reinterpret_cast<volatile PlayerCarRecord*>(address);
        if (record->key == key)
            return reinterpret_cast<PlayerCarRecord*>(address);
    }
    return nullptr;
}

PlayerCarWideRow* NFS_THISCALL FEPlayerCarDB::WideRowByIndex(
        const FEPlayerCarDB* self, unsigned char index) {
    // Native lookup accepts the inclusive boundary75, despite creation's
    // scan over75 rows. Do not normalize this into a creation-range test.
    if (index > 75)
        return nullptr;
    return reinterpret_cast<PlayerCarWideRow*>(reinterpret_cast<unsigned>(self) +
        0xfa0u + static_cast<unsigned>(index) * sizeof(PlayerCarWideRow));
}

// Remaining raw/named clients need this existing public ECX preservation:
// native58EE30 carries the database onward to56F120 at58EEA0. Only the argument
// copy and that live receiver are transported; no native private home is cloned.
__attribute__((naked, noipa)) void* NFS_THISCALL FindRecord_56ecc0(void*, unsigned) {
    asm volatile("pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl 8(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c0\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "popl %%ecx\n\t.cfi_adjust_cfa_offset -4\n\tret $4"
                 :: "i"(&FEPlayerCarDB::LookupRecord) : "memory");
}

// Compatibility for still-named clients, including the accepted online
// pending-argument call. The algorithm and native binding belong to the owner.
void* NFS_THISCALL RecordAt_56f100(void* self, unsigned char index) {
    return FEPlayerCarDB::WideRowByIndex(static_cast<FEPlayerCarDB*>(self), index);
}
} // namespace nfs::frontend

NFS_BIND_CODE(0x0056ecc0, nfs::frontend::FindRecord_56ecc0);
NFS_DIAGNOSTIC_CODE(0x0056ecc0, nfs::frontend::FindRecord_56ecc0);
NFS_BIND_CODE(0x0056f100, nfs::frontend::FEPlayerCarDB::WideRowByIndex);
NFS_DIAGNOSTIC_CODE(0x0056f100, nfs::frontend::FEPlayerCarDB::WideRowByIndex);
