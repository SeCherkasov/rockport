#include "game/anim/resources/animation_library_allocators.h"
#include "game/anim/resources/symbol_registries.h"

#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
namespace {
struct AnimationRegistryStorage {
    AnimationSymbolTable global;
    AnimationSymbolTables loaders;
    AnimationSymbolTables objects;
};
static_assert(offsetof(AnimationRegistryStorage, loaders) == 0x14);
static_assert(offsetof(AnimationRegistryStorage, objects) == 0x3c);
static_assert(sizeof(AnimationRegistryStorage) == 0x64);
static_assert(alignof(AnimationRegistryStorage) == 4);

AnimationRegistryStorage& Registries() {
    static constinit AnimationRegistryStorage registries{};
    return registries;
}
}  // namespace

AnimationSymbolTable& AnimationSymbols::GlobalRegistry() {
    return Registries().global;
}

AnimationSymbolTables& AnimationSymbolTables::ObjectRegistry() {
    return Registries().objects;
}

AnimationSymbolTables& AnimationSymbolTables::LoaderRegistry() {
    return Registries().loaders;
}

void AnimationSymbolTables::Initialize() {
    const auto* const capacity = reinterpret_cast<const volatile unsigned*>(NFS_AT(data_008EE4E0));
    const auto initialize = [capacity](AnimationSymbolTable& table) {
        table.count = 0;
        table.capacity = *capacity;
        table.buckets = nullptr;
        table.resolvers = nullptr;
    };
    initialize(first);
    initialize(second);
}

void AnimationSymbolTable::Destroy() {
    using ReleaseBuckets = void(void*, unsigned);
    Clear();
    auto* const buckets = this->buckets;
    if (buckets != nullptr) {
        const unsigned bytes = capacity << 2;
        auto* const release =
            ::nfs::anim::ReadAnimationReleaser<ReleaseBuckets, true>();
        release(const_cast<AnimationSymbol**>(buckets), bytes);
        this->buckets = nullptr;
    }
}

namespace {
struct Lifetime {
    AnimationSymbolTables* tables;
    volatile int stage;
};

void ReleaseRemaining(void* payload);
void ReleaseCredit(void* payload) {
    auto& life = *static_cast<Lifetime*>(payload);
    if (life.stage == 1) {
        life.stage = 0;
        life.tables->second.Destroy();
    } else if (life.stage == 0) {
        life.stage = -1;
        life.tables->first.Destroy();
    }
}

void ReleaseRemaining(void* payload) {
    auto& life = *static_cast<Lifetime*>(payload);
    if (life.stage >= 0)
        platform::RunWithRuntimeCleanup(ReleaseCredit, ReleaseRemaining, payload);
}

void DestroyTables(void* payload) {
    auto& life = *static_cast<Lifetime*>(payload);
    auto& tables = *life.tables;
    // The explicit body releases both arrays before the two member credits.
    life.stage = 1;
    tables.first.Destroy();
    tables.second.Destroy();
    life.stage = 0;
    tables.second.Destroy();
    life.stage = -1;
    tables.first.Destroy();
}
}  // namespace

void AnimationSymbolTables::Destroy() {
    Lifetime life{this, -1};
    platform::RunWithRuntimeCleanup(DestroyTables, ReleaseRemaining, &life);
}
}  // namespace nfs::anim
