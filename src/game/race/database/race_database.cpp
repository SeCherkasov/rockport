#include "game/attrib/database/current_database.h"
#include "game/race/status/race_publication.h"
#include "game/race/database/race_database.h"
#include "game/race/database/race_catalog.h"
#include "game/race/parameters/custom_race.h"

#include "game/attrib/database/database.h"
#include "game/memory/heap/general_heap.h"
#include "game/memory/pools/fast_memory.h"
#include "game/memory/runtime_memory.h"
#include "game/race/activities/gameplay_activity.h"
#include "core/fill.h"
#include "core/hash.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"


namespace nfs::race {
RaceDatabase* RaceDatabase::Current() {
    return *reinterpret_cast<RaceDatabase**>(::nfs::race::PublishedRaceDatabase::Address());
}

RaceDatabase* RaceDatabase::Construct(void* storage) {
    auto* const database = static_cast<RaceDatabase*>(storage);
    database->raceCount = 0;
    database->customRaceCount = 0;
    database->packedRaces = nullptr;
    database->races = nullptr;
    database->binCount = 0;
    database->bins = nullptr;
    database->binClass = attrib::Database::FindClass(
        ::nfs::attrib::CurrentDatabase(), 0x5cea9d46u);
    database->currentRace = nullptr;
    database->currentRaceMode = 0;
    database->scores = nullptr;
    database->InitializeBins();
    database->InitializeRaces();
    database->AllocateScores();
    return database;
}

void RaceDatabase::InitializeRaces() {
    const unsigned count = RaceCatalog::Collect(*this, nullptr);
    raceCount = count;
    customRaceCount = 0;
    packedRaces = static_cast<PackedRaceRecord*>(
        memory::GeneralHeap::Allocate(count * 48u, 0));
    races = static_cast<RaceParameters*>(
        memory::GeneralHeap::Allocate(raceCount * sizeof(RaceParameters), 0));
    for (auto& slot : customRaces) { slot = nullptr; }
    RaceCatalog::Collect(*this, races);
}

RaceParameters*& RaceDatabase::CustomSlot(unsigned index) {
    // Native storage uses a byte offset, including its unchecked overflow
    // behavior. Do not let a C++ fixed-array bound change that contract.
    return *reinterpret_cast<RaceParameters**>(
        reinterpret_cast<unsigned>(this) + 0x10u + index * 4u);
}

RaceParameters* RaceDatabase::Entry(unsigned index, unsigned inlineCount,
                                    unsigned byteOffset) const {
    if (index < inlineCount) {
        return reinterpret_cast<RaceParameters*>(
            reinterpret_cast<unsigned>(races) + byteOffset);
    }
    return *reinterpret_cast<RaceParameters* const*>(
        reinterpret_cast<unsigned>(this) + 0x10u + (index - inlineCount) * 4u);
}

RaceParameters* RaceDatabase::FindByEventHash(unsigned eventHash) {
    unsigned inlineCount = raceCount;
    unsigned total = inlineCount + customRaceCount;
    if (total == 0) { return nullptr; }
    unsigned index = 0;
    unsigned offset = 0;
    do {
        RaceParameters* const entry = Entry(index, inlineCount, offset);
        if (entry->EventHash() == eventHash) { return entry; }
        // Refreshing the entry can publish new storage and both new counts.
        inlineCount = raceCount;
        total = inlineCount + customRaceCount;
        ++index;
        offset += sizeof(RaceParameters);
    } while (index < total);
    return nullptr;
}

RaceParameters* RaceDatabase::FindByCollectionKey(unsigned key) const {
    unsigned inlineCount = raceCount;
    unsigned total = inlineCount + customRaceCount;
    if (total == 0) { return nullptr; }
    unsigned index = 0;
    unsigned offset = 0;
    do {
        RaceParameters* const entry = Entry(index, inlineCount, offset);
        if (entry->CollectionKey() == key) { return entry; }
        inlineCount = raceCount;
        total = inlineCount + customRaceCount;
        ++index;
        offset += sizeof(RaceParameters);
    } while (index < total);
    return nullptr;
}

RaceParameters* RaceDatabase::FindForActivity(const GameplayActivity* activity) const {
    return FindByCollectionKey(activity->object.attributes.Key());
}

RaceBin* RaceDatabase::FindBin(unsigned number) const {
    const unsigned count = binCount;
    RaceBin* const base = bins;
    for (unsigned index = 0; index < count; ++index) {
        RaceBin* const entry = base + index;
        void* value = entry->attributes.ValuePointer(0x6ce23062u, 0);
        if (value == nullptr) { value = attrib::DefaultValuePtr(4); }
        if (*static_cast<unsigned*>(value) == number) { return entry; }
    }
    return nullptr;
}

int RaceDatabase::LoadBinProgress(const unsigned char* block) {
    const unsigned char* cursor = block + 4;
    unsigned count = *reinterpret_cast<const unsigned*>(block);
    while (count != 0) {
        const auto number = *reinterpret_cast<const unsigned short*>(cursor);
        const auto length = *reinterpret_cast<const unsigned short*>(cursor + 2);
        cursor += 4;
        if (RaceBin* const bin = FindBin(number)) {
            // One raw word, not two converted counters. The input can alias
            // the bin itself, so read it before the destination write.
            bin->LoadProgress(reinterpret_cast<const unsigned*>(cursor));
        }
        cursor += length;
        --count;
    }
    return static_cast<int>(reinterpret_cast<unsigned>(cursor) -
                            reinterpret_cast<unsigned>(block));
}

void RaceDatabase::RefreshBins() {
    unsigned offset = 0;
    for (unsigned index = 0; index < binCount; ++index, offset += sizeof(RaceBin)) {
        auto* const bin = reinterpret_cast<RaceBin*>(
            reinterpret_cast<unsigned>(bins) + offset);
        bin->RefreshProgress();
    }
}

RaceParameters* RaceDatabase::CreateCustomRace(RaceDatabase* database,
                                               RaceParameters* source) {
    if (source == nullptr) { return nullptr; }
    source->Refresh();
    const unsigned index = database->customRaceCount;
    database->customRaceCount = index + 1u;
    void* const block = memory::FastMem::Global().Allocate(0x24u, nullptr);
    RaceParameters* const result = block == nullptr ? nullptr :
        &static_cast<CustomRace*>(block)->Initialize(source)->params;
    // The native unwind action at8762a0 calls5db2d0, a bare RET. It neither
    // frees the block nor rolls the count back when construction throws.
    database->CustomSlot(index) = result;
    return result;
}
}  // namespace nfs::race
