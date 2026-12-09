#include "game/attrib/vaults/gameplay_manager.h"
#include "game/attrib/vaults/gameplay_lookup.h"
#include "game/race/objects/gameplay_object.h"

namespace nfs::attrib {

//5e41a0: the table capacity and storage are read again on each probe.
void GameplayManager::RegisterObject(race::GameplayObject* object) {
    const unsigned collectionKey = object->attributes.Key();
    const unsigned key = collectionKey >> (field_60 & 31u);
    const unsigned mask = field_70;
    unsigned index = key & mask;
    for (unsigned probe = 0; probe < field_6c; ++probe) {
        auto* const slot = static_cast<GameplayLookupSlot*>(raceData) + index;
        if (slot->value == 0) {
            const unsigned longest = field_74;
            field_74 = longest < probe ? probe : longest;
            slot->key = key;
            slot->value = reinterpret_cast<unsigned>(object);
            return;
        }
        index = (index + 1u) & mask;
    }
}

//5dd8e0: deletion matches the shifted collection key, including empty slots.
void GameplayManager::UnregisterObject(race::GameplayObject* object) {
    const unsigned collectionKey = object->attributes.Key();
    const unsigned key = collectionKey >> (field_60 & 31u);
    const unsigned mask = field_70;
    const unsigned limit = field_74;
    auto* const slots = static_cast<GameplayLookupSlot*>(raceData);
    unsigned index = key & mask;
    unsigned probe = 0;
    do {
        if (slots[index].key == key) {
            slots[index].key = 0;
            slots[index].value = 0;
            return;
        }
        index = (index + 1u) & mask;
        ++probe;
    } while (probe <= limit);
}

}  // namespace nfs::attrib
