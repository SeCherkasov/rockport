#include "core/original_data/shared/simulation_dispatch_tables.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/memory/runtime_memory.h"
#include "game/sim/effect_collection.h"

#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::sim {
namespace {
IndexedEffect* EffectFromLink(EffectRingLink* link) {
    return link != nullptr
        ? reinterpret_cast<IndexedEffect*>(reinterpret_cast<unsigned>(link) - 0x18u)
        : nullptr;
}

EffectRingLink* LinkFromEffect(IndexedEffect* effect) {
    return effect != nullptr
        ? reinterpret_cast<EffectRingLink*>(reinterpret_cast<unsigned>(effect) + 0x18u)
        : nullptr;
}

struct Creation {
    EffectCollection* collection;
    volatile unsigned* arguments;
    IndexedEffect* volatile allocated;
    volatile int stage;
};

void ReleaseUnconstructed(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    if (state.stage >= 0) {
        state.stage = -1;
        ::nfs::memory::runtime::Release(state.allocated);
    }
}

void CreateEffect(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    auto* const effect = static_cast<IndexedEffect*>(
        ::nfs::memory::runtime::Allocate(sizeof(IndexedEffect)));
    state.allocated = effect;
    state.stage = 0;
    if (effect != nullptr) {
        EffectCollection* const collection = state.collection;
        auto* const attributes = static_cast<EffectAttributes*>(
            collection->table->attributes(collection));
        EffectCollectionTable* const capturedTable = collection->table;
        const unsigned kind = attributes->kind;
        void* const source = capturedTable->source(collection);
        SimEffect::Initialize(effect, source, kind);
        const unsigned key = state.arguments[0];
        effect->effect.link.table = NFS_AT(simEffectCollectionLinkDispatch);
        effect->key = key;
    }
    state.stage = -1;
}
}  // namespace

void EffectCollection::Apply(unsigned key, void* first, const void* origin,
                              const void* heading, unsigned flag) {
    volatile unsigned arguments[]{key, reinterpret_cast<unsigned>(first),
        reinterpret_cast<unsigned>(origin), reinterpret_cast<unsigned>(heading), flag};
    ApplyArguments(arguments);
}

void EffectCollection::ApplyArguments(volatile unsigned* arguments) {
    const unsigned key = arguments[0];
    if (key == *reinterpret_cast<const volatile unsigned*>(NFS_AT(sharedNullGameKey))) return;

    auto* const anchor = reinterpret_cast<EffectRingLink*>(
        reinterpret_cast<unsigned>(this) + 0x58u);
    EffectRingLink* node = anchor->next;
    IndexedEffect* effect;
    for (;;) {
        effect = EffectFromLink(node);
        IndexedEffect* const end = EffectFromLink(anchor);
        if (effect == end) {
            effect = nullptr;
            break;
        }
        if (effect->key == key) break;
        node = LinkFromEffect(effect)->next;
    }

    if (effect == nullptr) {
        Creation state{this, arguments, nullptr, -1};
        platform::RunWithRuntimeCleanup(CreateEffect, ReleaseUnconstructed, &state);
        effect = state.allocated;
        EffectRingLink* const inserted = LinkFromEffect(effect);
        EffectRingLink* const previous = anchor->previous;
        previous->next = inserted;
        anchor->previous = inserted;
        inserted->previous = previous;
        inserted->next = anchor;
    }

    const unsigned flag = arguments[4];
    const void* const heading = reinterpret_cast<void*>(arguments[3]);
    const void* const origin = reinterpret_cast<void*>(arguments[2]);
    void* const first = reinterpret_cast<void*>(arguments[1]);
    effect->effect.Set(first, origin, heading, 0u, static_cast<unsigned char>(flag), 0u);
}
}  // namespace nfs::sim
