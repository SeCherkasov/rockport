#include <algorithm>

#include "game/containers/partition_sort.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/attrib/vaults/gameplay_key_detail.h"

#include "core/hash.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/database/attribute_class.h"
#include "game/attrib/instances/default_value.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"

namespace nfs::attrib {
namespace {

// 0x005F1780. How far a set of keys can be trimmed from the top and still
// stay apart.
//
// The window starts as the top `width` bits and the answer as the position of
// its low end, thirty-two less the width. Every round clears the bits above
// the window from every key, sorts the keys through 0x005EF130, and walks the
// sorted run looking for two neighbours whose windows agree. Two that agree
// mean the window is too high: it and the clearing mask both slide down by
// one bit and the round runs again. A round with no pair agreeing is the
// answer, and running the window off the bottom is the failure -- zero.
//
// Fewer than two keys, or a width past thirty-two, are answered zero without
// any work. The shift counts are masked to five bits here because that is
// what the instruction does and C++ leaves it open; a width of thirty-two
// gives a window of nothing, which collides at once.
unsigned FindDistinctKeyWindow(unsigned* keys, unsigned count, unsigned width) {
    if (count < 2u) {
        return 0u;
    }

    unsigned window = 1u << (width & 31u);
    int position = 32 - static_cast<int>(width);
    window = (window - 1u) << (static_cast<unsigned>(position) & 31u);
    unsigned keep = 0xffffffffu;

    if (position < 0) {
        return 0u;
    }

    for (;;) {
        for (unsigned i = 0u; i < count; ++i) {
            keys[i] &= keep;
        }

        nfs::containers::PartitionSort::SortGameplayKeys(
            keys, keys + count, static_cast<int>(count));

        unsigned i = 1u;
        while (i < count) {
            if ((keys[i] & window) == (keys[i - 1] & window)) {
                break;
            }
            ++i;
        }
        if (i >= count) {
            return static_cast<unsigned>(position);
        }

        keep >>= 1;
        window >>= 1;
        --position;
        if (position < 0) {
            return 0u;
        }
    }
}

struct KeyMeasurement {
    GameplayManager* manager;
    CollectionHandle handle;
    bool handleArmed;
};

void ReleaseHandle(void* payload) {
    auto& operation = *static_cast<KeyMeasurement*>(payload);
    if (operation.handleArmed) {
        operation.handleArmed = false;
        operation.handle.Release();
    }
}

void MeasureKeys(void* payload) {
    auto& operation = *static_cast<KeyMeasurement*>(payload);
    GameplayManager& manager = *operation.manager;
    const unsigned collections = manager.VaultClass()->CollectionCount();
    const unsigned total = manager.VaultClass()->self->field_count + collections;
    const unsigned wanted = collections < total ? total : collections;
    auto* const keys = static_cast<unsigned*>(memory::runtime::Allocate(wanted * 4u));
    Class* const firstClass = manager.VaultClass();
    manager.field_60 = 0;
    unsigned out = reinterpret_cast<unsigned>(keys);
    unsigned key = firstClass->FirstFieldKey();
    while (key != 0) {
        *reinterpret_cast<unsigned*>(out) = key;
        out += 4u;
        key = manager.VaultClass()->NextFieldKey(key);
    }

    unsigned collectionKey = manager.VaultClass()->FirstCollectionKey();
    while (collectionKey != 0) {
        operation.handle.Initialize(
            Database::FindCollection(0x5cea9d46u, collectionKey), 0, nullptr);
        // State0 in5f3016 precedes fallback; state1 has the same handle cleanup.
        const unsigned base = operation.handle.base;
        operation.handleArmed = true;
        if (base == 0) {
            operation.handle.base = reinterpret_cast<unsigned>(DefaultValuePtr(8));
        }
        const char* const name = *reinterpret_cast<const char* const*>(operation.handle.base);
        *reinterpret_cast<unsigned*>(out) = HashString(detail::GameplayBaseName(name));
        out += 4u;
        collectionKey = manager.VaultClass()->NextCollectionKey(collectionKey);
        // The original disarms before normal Release, including its callbacks.
        ReleaseHandle(payload);
    }

    const unsigned first = reinterpret_cast<unsigned>(keys);
    const int ideal = static_cast<int>(out - first) >> 2;
    nfs::containers::PartitionSort::SortGameplayKeys(reinterpret_cast<unsigned char*>(keys),
        reinterpret_cast<unsigned char*>(out), ideal);
    unsigned* const end = std::unique(keys, reinterpret_cast<unsigned*>(out));
    const unsigned count = static_cast<unsigned>(
        static_cast<int>(reinterpret_cast<unsigned>(end) - first) >> 2);
    manager.unk_5c = FindDistinctKeyWindow(keys, count, 0x18u);
    // Original scope owns only the handle. Scratch is freed only on success.
    memory::runtime::Release(keys);
}

}  // namespace

void GameplayManager::MeasureKeyWidth() {
    KeyMeasurement operation;
    operation.manager = this;
    operation.handleArmed = false;
    platform::RunWithRuntimeCleanup(MeasureKeys, ReleaseHandle, &operation);
}

}  // namespace nfs::attrib
