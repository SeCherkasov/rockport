#include "game/race/database/race_database.h"
#include "game/race/parameters/custom_race.h"
#include "game/memory/allocation/attribute_allocator.h"
#include "core/hook.h"

namespace nfs::race {

void NFS_THISCALL RaceDatabase::LoadVaultAttributes(
    RaceDatabase* database, unsigned vaultKey) {
    auto& fields = *static_cast<volatile RaceDatabase*>(database);
    unsigned inlineCount = fields.raceCount;
    if (inlineCount + fields.customRaceCount == 0) { return; }
    unsigned index = 0;
    unsigned offset = 0;
    do {
        RaceParameters* const record = database->Entry(index, inlineCount, offset);
        if (reinterpret_cast<unsigned>(
                static_cast<volatile RaceParameters*>(record)->firstPending) == vaultKey) {
            record->EnsureAttributes();
        }
        inlineCount = fields.raceCount;
        const unsigned total = inlineCount + fields.customRaceCount;
        ++index;
        offset += sizeof(RaceParameters);
        if (index >= total) { break; }
    } while (true);
}

// Keep the caller's actual S4 cell: native release rereads its key after
// callbacks and again for the current custom race. TC1 still returns ret 4.
void NFS_THISCALL __attribute__((naked, noipa))
RaceDatabase::ReleaseVaultAttributes(RaceDatabase*, unsigned) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        "pushl %%ecx\n\t"
        "call %c0\n\t"
        "addl $8, %%esp\n\t"
        "ret $4"
        :: "i"(&RaceDatabase::ReleaseVaultAttributesFromKey) : "memory");
}

void RaceDatabase::ReleaseVaultAttributesFromKey(
    RaceDatabase* database, const volatile unsigned* vaultKey) {
    auto& fields = *static_cast<volatile RaceDatabase*>(database);
    if (fields.raceCount + fields.customRaceCount != 0) {
        unsigned index = 0;
        unsigned offset = 0;
        do {
            RaceParameters* const record = database->Entry(index, fields.raceCount, offset);
            auto& current = *static_cast<volatile RaceParameters*>(record);
            if (reinterpret_cast<unsigned>(current.firstPending) == *vaultKey) {
                attrib::CollectionHandle* const payload = current.attributes;
                if (payload != nullptr) {
                    payload->Release();
                    memory::AttributeAllocation::AdjustAccountedBytes(0x14u, 0u);
                    memory::AttributeAllocation::Current()->Free(payload, 0x14u, nullptr);
                    current.attributes = nullptr;
                }
            }
            const unsigned total = fields.raceCount + fields.customRaceCount;
            ++index;
            offset += sizeof(RaceParameters);
            if (index >= total) { break; }
        } while (true);
    }
    RaceParameters* const current = fields.currentRace;
    if (current != nullptr && reinterpret_cast<unsigned>(
            static_cast<volatile RaceParameters*>(current)->firstPending) == *vaultKey) {
        if (reinterpret_cast<const volatile CustomRace*>(current)->owned != 0) {
            database->RemoveCustomRace(current);
        }
        fields.currentRace = nullptr;
        fields.currentRaceMode = 0;
    }
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005e9930, nfs::race::RaceDatabase::LoadVaultAttributes);
NFS_DIAGNOSTIC_CODE(0x005e9930, nfs::race::RaceDatabase::LoadVaultAttributes);
NFS_BIND_CODE(0x005e38d0, nfs::race::RaceDatabase::ReleaseVaultAttributes);
NFS_DIAGNOSTIC_CODE(0x005e38d0, nfs::race::RaceDatabase::ReleaseVaultAttributes);
