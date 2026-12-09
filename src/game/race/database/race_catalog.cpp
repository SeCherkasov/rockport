#include "game/race/database/race_catalog.h"

#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/database/attribute_class.h"
#include "game/attrib/instances/default_value.h"
#include "game/race/database/race_database.h"
#include "platform/runtime_cleanup.h"


namespace nfs::race {
namespace {
constexpr unsigned kGameplayClass = 0x5cea9d46u;
constexpr unsigned kRaceCollection = 0xd1e66b67u;

struct HandleScope {
    attrib::CollectionHandle handle;
    volatile bool armed;
};

void ReleaseHandle(void* payload) {
    auto& scope = *static_cast<HandleScope*>(payload);
    if (scope.armed) {
        scope.armed = false;
        scope.handle.Release();
    }
}

void UseDefaultBase(HandleScope& scope) {
    if (scope.handle.base == 0) {
        scope.handle.base = reinterpret_cast<unsigned>(attrib::DefaultValuePtr(8));
    }
}

struct AncestorStep {
    HandleScope scope;
    attrib::CollectionHandle* root;
    unsigned key;
    bool matched;
};

void InspectAncestor(void* payload) {
    auto& step = *static_cast<AncestorStep*>(payload);
    step.scope.handle.Initialize(attrib::Database::FindCollection(
        kGameplayClass, step.key), 0, nullptr);
    step.scope.armed = true;
    UseDefaultBase(step.scope);
    // Native 5e376c reads the candidate level before the root on every turn.
    const unsigned key = step.scope.handle.Key();
    step.matched = key == step.root->Key();
    if (!step.matched) {
        step.key = step.scope.handle.ParentKey();
    }
}

struct RaceClassification {
    HandleScope root;
    attrib::CollectionHandle* candidate;
    bool matched;
};

void InspectRaceAncestry(void* payload) {
    auto& classification = *static_cast<RaceClassification*>(payload);
    classification.root.handle.BindByKey(kGameplayClass, kRaceCollection, 8);
    classification.root.armed = true;
    void* guard = classification.candidate->ValuePointer(0x3e9156cau, 0);
    if (guard == nullptr) { guard = attrib::DefaultValuePtr(1); }
    if (*static_cast<const unsigned char*>(guard) != 0) { return; }

    unsigned key = classification.candidate->ParentKey();
    while (key != 0) {
        AncestorStep step{{{}, false}, &classification.root.handle, key, false};
        platform::RunWithRuntimeCleanup(InspectAncestor, ReleaseHandle, &step);
        if (step.matched) {
            classification.matched = true;
            return;
        }
        key = step.key;
    }
}

struct CatalogStep {
    HandleScope scope;
    RaceDatabase* database;
    RaceParameters* output;
    unsigned key;
    unsigned count;
};

void CollectRace(void* payload) {
    auto& step = *static_cast<CatalogStep*>(payload);
    step.scope.handle.Initialize(attrib::Database::FindCollection(
        kGameplayClass, step.key), 0, nullptr);
    step.scope.armed = true;
    UseDefaultBase(step.scope);
    if (RaceCatalog::IsRace(step.scope.handle)) {
        if (step.output != nullptr) {
            // Preserve the native wrapping address and its zero-address guard.
            auto* const record = reinterpret_cast<RaceParameters*>(
                reinterpret_cast<unsigned>(step.output) + step.count * 20u);
            if (record != nullptr) {
                void* const packed = reinterpret_cast<void*>(
                    reinterpret_cast<unsigned>(step.database->packedRaces) +
                    step.count * 48u);
                record->Initialize(step.key, static_cast<PackedRaceRecord*>(packed));
            }
        }
        ++step.count;
    }
    // The class is reloaded after callbacks, and the next key is obtained
    // while this collection is still held (603405..60341c).
    step.key = step.database->binClass->NextCollectionKey(step.key);
}
}  // namespace

bool RaceCatalog::IsRace(attrib::CollectionHandle& candidate) {
    RaceClassification classification{{{}, false}, &candidate, false};
    platform::RunWithRuntimeCleanup(InspectRaceAncestry, ReleaseHandle, &classification);
    return classification.matched;
}

unsigned RaceCatalog::Collect(RaceDatabase& database, RaceParameters* output) {
    unsigned key = database.binClass->FirstCollectionKey();
    unsigned count = 0;
    while (key != 0) {
        CatalogStep step{{{}, false}, &database, output, key, count};
        // States 0/1 both release the temporary handle; state 2's placement
        // cleanup at 401060 is empty. Already built records stay in the array.
        platform::RunWithRuntimeCleanup(CollectRace, ReleaseHandle, &step);
        key = step.key;
        count = step.count;
    }
    return count;
}
}  // namespace nfs::race
