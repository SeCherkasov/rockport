#include "game/array/element_lifetime.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/race/database/race_database.h"
#include "game/memory/heap/general_heap.h"
#include "game/memory/runtime_memory.h"
#include "core/original.h"

namespace nfs::race {
namespace {
using DeleteParameters = RaceParameters* NFS_THISCALL(RaceParameters*, unsigned);
struct __attribute__((may_alias)) ParameterDeletionTable {
    void* unk_00;
    void* unk_04;
    DeleteParameters* deleteParameters;
};
static_assert(offsetof(ParameterDeletionTable, deleteParameters) == 8);

void DeleteParametersVirtually(RaceParameters* parameters, unsigned flags) {
    const unsigned tableWord = static_cast<volatile RaceParameters*>(parameters)->vtable;
    const auto* table = reinterpret_cast<const volatile ParameterDeletionTable*>(tableWord);
    table->deleteParameters(parameters, flags);
}

unsigned FreshRaceCount(volatile RaceDatabase& database) {
    const unsigned customCount = database.customRaceCount;
    const unsigned normalCount = database.raceCount;
    return customCount + normalCount;
}
} // namespace

void RaceDatabase::ReleaseRaces() {
    auto& fields = *static_cast<volatile RaceDatabase*>(this);
    for (unsigned slot = 0; slot != 4; ++slot) {
        RaceParameters* const owned = fields.customRaces[slot];
        if (owned != nullptr) {
            DeleteParametersVirtually(owned, 1);
            fields.customRaces[slot] = nullptr;
        }
    }
    if (fields.races != nullptr) {
        unsigned index = 0;
        unsigned offset = 0;
        while (index < FreshRaceCount(fields)) {
            auto* const parameters = reinterpret_cast<RaceParameters*>(
                reinterpret_cast<unsigned>(fields.races) + offset);
            DeleteParametersVirtually(parameters, 0);
            ++index;
            offset += sizeof(RaceParameters);
        }
        // A destructor can replace the backing array, so free its fresh cell.
        memory::GeneralHeap::Free(fields.races);
        fields.races = nullptr;
    }
    PackedRaceRecord* const packed = fields.packedRaces;
    if (packed != nullptr) {
        memory::GeneralHeap::Free(packed);
        fields.packedRaces = nullptr;
    }
    fields.raceCount = 0;
    fields.customRaceCount = 0;
}

void RaceDatabase::ReleaseBins() {
    auto& fields = *static_cast<volatile RaceDatabase*>(this);
    if (fields.bins == nullptr) {
        fields.binCount = 0;
        return;
    }
    unsigned index = 0;
    unsigned offset = 0;
    while (index < fields.binCount) {
        auto* const bin = reinterpret_cast<RaceBin*>(
            reinterpret_cast<unsigned>(fields.bins) + offset);
        ::nfs::attrib::HandleRelease(&bin->attributes);
        ++index;
        offset += sizeof(RaceBin);
    }
    RaceBin* const array = fields.bins;
    if (array != nullptr) {
        const unsigned headerAddress = reinterpret_cast<unsigned>(array) - 4u;
        const int count = *reinterpret_cast<const volatile int*>(headerAddress);
        // Native performs this iterator after the forward pass as well.
        ::nfs::array::DestroyElements(array, sizeof(RaceBin), count,
            reinterpret_cast<::nfs::array::ElementLifetimeCallback*>(&::nfs::attrib::HandleRelease));
        memory::runtime::Release(reinterpret_cast<void*>(headerAddress));
    }
    fields.bins = nullptr;
    fields.binCount = 0;
}

void RaceDatabase::Unload() {
    auto& fields = *static_cast<volatile RaceDatabase*>(this);
    ClearCurrentRace();
    ReleaseRaces();
    ReleaseBins();
    RaceScore* const scoreStorage = fields.scores;
    if (scoreStorage != nullptr) {
        memory::GeneralHeap::Free(scoreStorage);
        fields.scores = nullptr;
    }
}
} // namespace nfs::race
