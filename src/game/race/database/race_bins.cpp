#include "game/race/database/race_database.h"

#include "core/original.h"
#include "game/attrib/database/database.h"
#include "game/attrib/database/attribute_class.h"
#include "game/attrib/instances/default_value.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"

namespace nfs::attrib {
// Existing one-word stdcall/AL predicate; its inner native frame is separate.
unsigned char NFS_STDCALL SameCollection_5e3800(CollectionHandle*);
}

namespace nfs::race {
namespace {
struct CollectBin {
    RaceDatabase* database;
    RaceBin* output;
    unsigned key;
    unsigned matched;
    attrib::CollectionHandle handle;
    bool armed;
};

void ReleaseBinHandle(void* payload) {
    auto& operation = *static_cast<CollectBin*>(payload);
    if (operation.armed) {
        operation.armed = false;
        operation.handle.Release();
    }
}

void CollectOneBin(void* payload) {
    auto& operation = *static_cast<CollectBin*>(payload);
    if (operation.handle.base == 0) {
        operation.handle.base = reinterpret_cast<unsigned>(attrib::DefaultValuePtr(8));
    }
    // States 0 and 1 both release this handle: 5d94d0 is JMP45a430.
    // State 2's placement-delete401060 is bare RET, then unwinds state1.
    if (attrib::SameCollection_5e3800(&operation.handle) != 0) {
        if (operation.output != nullptr) {
            const unsigned address = reinterpret_cast<unsigned>(operation.output) +
                                     operation.matched * sizeof(RaceBin);
            if (address != 0) {
                reinterpret_cast<RaceBin*>(address)->Initialize(operation.key);
            }
        }
        ++operation.matched;
    }
    operation.key = operation.database->binClass->NextCollectionKey(operation.key);
    operation.armed = false;
    operation.handle.Release();
}
}  // namespace

unsigned RaceDatabase::CollectBins(RaceBin* output) {
    CollectBin operation;
    operation.database = this;
    operation.output = output;
    operation.key = binClass->FirstCollectionKey();
    operation.matched = 0;
    while (operation.key != 0) {
        operation.handle.Initialize(
            attrib::Database::FindCollection(0x5cea9d46u, operation.key), 0, nullptr);
        // Original arms after Initialize, before the fallback and predicate.
        operation.armed = true;
        platform::RunWithRuntimeCleanup(CollectOneBin, ReleaseBinHandle, &operation);
    }
    return operation.matched;
}

unsigned RaceDatabase::InitializeBins() {
    const unsigned count = CollectBins(nullptr);
    binCount = count;
    auto* const storage = static_cast<RaceBin*>(memory::runtime::Allocate(count * sizeof(RaceBin)));
    bins = storage;
    return CollectBins(storage);
}
}  // namespace nfs::race
