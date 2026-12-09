#include "game/race/objects/gameplay_object.h"

#include "core/original.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/attrib/vaults/gameplay_entry_refs.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/race/placements/gameplay_trigger.h"
#include "core/original_data/shared/objects.h"

namespace nfs::race {

void GameplayObject::MarkStreamUse(unsigned char mark) {
    auto& storage = *static_cast<volatile GameplayObject*>(this);
    unsigned index = 0;
    if (storage.referenceCount != 0) {
        for (;;) {
            auto* const pairs = static_cast<volatile attrib::GameplayEntryReference*>(
                storage.references);
            attrib::GameplayEntryReferences* const dependency = pairs[index].entry;
            const unsigned wanted = dependency->collection.Key();
            GameplayObject* const found = GameplayObjectRegistry::FindMarker(wanted);
            if (found != nullptr) {
                auto* const trigger = reinterpret_cast<GameplayTrigger*>(found);
                if (mark != 0) {
                    trigger->AddActivationReference();
                } else {
                    trigger->RemoveActivationReference();
                }
            }
            // Both the array and this count can change during activation.
            const unsigned count = storage.referenceCount;
            ++index;
            if (index >= count) {
                break;
            }
        }
    }

    constexpr unsigned kStreamNames = 0x916e0e78u;
    attrib::CollectionHandle* const handle = &attributes;
    unsigned valueIndex = 0;
    if (attrib::ValueCount<kStreamNames>(handle) == 0) {
        return;
    }
    do {
        void* value = handle->ValuePointer(kStreamNames, static_cast<int>(valueIndex));
        if (value == nullptr) {
            value = attrib::DefaultValuePtr(4);
        }

        // Native captures the manager before reading the returned key word.
        auto* const manager = ::nfs::attrib::GameplayManager::Current();
        const unsigned rawKey = *static_cast<const volatile unsigned*>(value);
        auto& table = *static_cast<volatile attrib::GameplayManager*>(manager);
        const unsigned shift = table.field_60;
        const unsigned mask = table.field_70;
        auto* const slots = static_cast<volatile attrib::GameplayEntryRefSlot*>(table.raceData);
        const unsigned wanted = rawKey >> (shift & 31u);
        unsigned slot = wanted & mask;
        unsigned probes = 0;
        attrib::GameplayEntryReferences* found = nullptr;
        for (;;) {
            if (slots[slot].shiftedKey == wanted) {
                found = slots[slot].entry;
                break;
            }
            slot = (slot + 1u) & mask;
            ++probes;
            // Unlike LookupEntry, this walk reads the limit at every probe.
            if (probes > table.field_74) {
                break;
            }
        }
        if (found != nullptr) {
            // RegisterObject stores gameplay objects in this common-prefix view.
            reinterpret_cast<GameplayObject*>(found)->MarkStreamUse(mark);
        }
        ++valueIndex;
    } while (valueIndex < attrib::ValueCount<kStreamNames>(handle));
}

}  // namespace nfs::race
