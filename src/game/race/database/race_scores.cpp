#include "game/race/database/race_database.h"

#include "game/memory/heap/general_heap.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/hash.h"

namespace nfs::race {
namespace {
using DDayRaceNames = char[5][8];
static_assert(sizeof(DDayRaceNames) == 0x28);

const DDayRaceNames& DDayRaceOrder() {
    static constexpr DDayRaceNames names = {
        "16.1.0", "16.2.2", "16.2.3", "16.1.1", "16.2.1",
    };
    return names;
}
}  // namespace

void RaceDatabase::AllocateScores() {
    scores = static_cast<RaceScore*>(
        memory::GeneralHeap::Allocate(raceCount << 4, 0x800u));
    ResetScores();
}

RaceScore* RaceDatabase::FindOrClaimScore(unsigned eventHash) {
    RaceScore* row = scores;
    const unsigned count = raceCount;
    for (unsigned index = 0; index < count; ++index, ++row) {
        if (row->eventHash == 0) { break; }
        if (row->eventHash == eventHash) { return row; }
    }
    // Profile compatibility includes claiming the next row on a full table.
    row->eventHash = eventHash;
    return row;
}

RaceScore* NFS_THISCALL RaceDatabase::ClearScoreFlag2(
    RaceDatabase* database, unsigned eventHash) {
    RaceScore* const row = database->FindOrClaimScore(eventHash);
    row->flags &= ~2u;
    return row;
}

void RaceDatabase::ResetScores() {
    RaceScore* const table = scores;
    if (table == nullptr) { return; }
    FillBlock(table, 0, raceCount * sizeof(RaceScore));
    if (raceCount == 0) { return; }
    unsigned index = 0;
    unsigned offset = 0;
    do {
        auto* const entry = reinterpret_cast<RaceParameters*>(
            reinterpret_cast<unsigned>(races) + offset);
        if (entry->ReadFlag(0x8cb01abfu, 4) == 0) {
            const auto first = entry->ReadFlag(0xb39ed8c3u, 0);
            const auto second = entry->ReadFlag(0x39509746u, 1);
            auto third = entry->ReadFlag(0xea855eafu, 2);
            if (entry->ReadFlag(0xff5ee5d6u, 5) != 0) { third = 0; }
            if (first != 0 || second != 0 || third != 0) {
                RaceScore* const row = FindOrClaimScore(entry->EventHash());
                if (first != 0 || third != 0) { row->flags |= 4u; }
                if (second != 0) { row->flags |= 0x10u; }
            }
        }
        ++index;
        offset += sizeof(RaceParameters);
    } while (index < raceCount);
}

void RaceDatabase::LoadScores(const unsigned* records, unsigned count) {
    FillBlock(scores, 0, raceCount << 4);
    unsigned* out = reinterpret_cast<unsigned*>(scores);
    unsigned filled = 0;
    for (unsigned index = 0; index < count; ++index, records += 4) {
        if (filled == raceCount) { break; }
        if (records[0] != 0 && FindByEventHash(records[0]) != nullptr) {
            out[0] = records[0];
            out[1] = records[1];
            out[2] = records[2];
            out[3] = records[3];
            ++filled;
            out += 4;
        }
    }
}

const char* RaceDatabase::NextDDayRace() {
    for (const auto& name : DDayRaceOrder()) {
        const unsigned key = HashString(name);
        RaceParameters* const race = FindByEventHash(key);
        RaceScore* const row = FindOrClaimScore(race->EventHash());
        if ((row->flags & 2u) == 0) { return name; }
    }
    return nullptr;
}
}  // namespace nfs::race

NFS_BIND_CODE(0x005dcbb0, nfs::race::RaceDatabase::ClearScoreFlag2);
NFS_DIAGNOSTIC_CODE(0x005dcbb0, nfs::race::RaceDatabase::ClearScoreFlag2);
