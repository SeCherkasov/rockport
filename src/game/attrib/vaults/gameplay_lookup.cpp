#include "game/attrib/vaults/gameplay_lookup.h"
#include "game/attrib/vaults/gameplay_manager.h"

namespace nfs::attrib {

unsigned GameplayManager::LookupEntry(unsigned rawKey) const {
    const unsigned shift = field_60;
    const unsigned limit = field_74;
    const unsigned mask = field_70;
    const auto* const slots = static_cast<const GameplayLookupSlot*>(raceData);
    const unsigned key = rawKey >> (shift & 31u);
    unsigned slot = key & mask;
    unsigned probe = 0;
    for (;;) {
        if (slots[slot].key == key) {
            return slots[slot].value;
        }
        slot = (slot + 1u) & mask;
        if (++probe > limit) {
            return 0;
        }
    }
}

}  // namespace nfs::attrib
