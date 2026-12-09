#include "game/race/status/race_publication.h"
#include "game/race/objects/gameplay_object.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/race/database/race_database.h"
#include "game/attrib/vaults/gameplay_records.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/race/parameters/race_parameters.h"

#include "core/original.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
void* NFS_THISCALL FindByTrimmedKey_5e2850(const void*, const unsigned*, unsigned char);
}
namespace nfs::race { void NFS_THISCALL Advance_5e1780(void*); }

namespace nfs::attrib {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
struct __attribute__((may_alias)) IconPayload {
    unsigned short unk_00;
    unsigned char flags;
};
struct __attribute__((may_alias)) RuntimeIconEntry {
    unsigned char unk_00[0x18];
    unsigned short flags;
    unsigned char unk_1a[0xa];
    RuntimeIconEntry* next;
    unsigned char unk_28[0x98];
    IconPayload* payload;
};
struct __attribute__((may_alias)) RegistrySlot {
    unsigned identity;
    unsigned flags;
    unsigned unk_08;
    unsigned unk_0c;
};
struct __attribute__((may_alias)) IconRegistry {
    unsigned count;
    unsigned char unk_04[0x38];
    RegistrySlot* slots;
};
struct __attribute__((may_alias)) IconKeyRecord {
    unsigned unk_00;
    CollectionHandle attributes;
};
struct __attribute__((may_alias)) ShiftedIconSlot {
    unsigned key;
    RuntimeIconEntry* entry;
};
struct __attribute__((may_alias)) ShiftedIconMap {
    unsigned char unk_00[0x60];
    unsigned shift;
    unsigned char unk_64[0xc];
    unsigned mask;
    unsigned probeLimit;
    ShiftedIconSlot* slots;
};
// Advance5e1780 reads both words: the old one-word local lost this filter.
struct IconCursor {
    RuntimeIconEntry* entry;
    unsigned mask;
};
static_assert(offsetof(IconPayload, flags) == 2);
static_assert(offsetof(RuntimeIconEntry, flags) == 0x18);
static_assert(offsetof(RuntimeIconEntry, next) == 0x24);
static_assert(offsetof(RuntimeIconEntry, payload) == 0xc0);
static_assert(sizeof(RegistrySlot) == 0x10);
static_assert(offsetof(IconRegistry, slots) == 0x3c);
static_assert(offsetof(IconKeyRecord, attributes) == 4);
static_assert(offsetof(ShiftedIconMap, mask) == 0x70);
static_assert(offsetof(ShiftedIconMap, probeLimit) == 0x74);
static_assert(offsetof(ShiftedIconMap, slots) == 0x78);
static_assert(offsetof(IconCursor, mask) == 4);

RegistrySlot* ClaimSlot(IconRegistry* registry, unsigned identity) {
    RegistrySlot* slot = registry->slots;
    for (unsigned index = 0; index < registry->count; ++index, ++slot) {
        if (slot->identity == 0) {
            break;
        }
        if (slot->identity == identity) {
            return slot;
        }
    }
    // The established caller still writes the trailing slot when full.
    slot->identity = identity;
    return slot;
}

bool UpdatePayload(RuntimeIconEntry* entry, bool visible) {
    IconPayload* payload = entry->payload;
    if (payload == nullptr) {
        return false;
    }
    if (visible) {
        payload->flags |= 1u;
        // The first byte store may alias the entry's payload pointer.
        entry->payload->flags |= 2u;
    } else {
        payload->flags &= 0xfeu;
        entry->payload->flags &= 0xfdu;
    }
    return true;
}
}

void GameplayManager::RefreshSpeedTrapIcons() {
    unsigned cursor = reinterpret_cast<unsigned>(field_b0);
    unsigned end = cursor + field_ac * sizeof(SpeedTrapRecord);
    if (cursor == 0 || cursor >= end) {
        return;
    }
    auto* map = reinterpret_cast<ShiftedIconMap*>(::nfs::attrib::GameplayManager::Current());
    for (;;) {
        const auto* const trap = reinterpret_cast<const SpeedTrapRecord*>(cursor);
        const unsigned wanted = trap->collectionKey >> (map->shift & 31u);
        const unsigned mask = map->mask;
        ShiftedIconSlot* const slots = map->slots;
        unsigned probe = mask & wanted;
        unsigned steps = 0;
        RuntimeIconEntry* entry = nullptr;
        for (;;) {
            if (slots[probe].key == wanted) {
                entry = slots[probe].entry;
                break;
            }
            probe = (probe + 1) & mask;
            if (++steps > map->probeLimit) {
                break;
            }
        }
        if (entry != nullptr && UpdatePayload(entry,
            (trap->flags & 2u) != 0 && (trap->flags & 4u) == 0)) {
            map = reinterpret_cast<ShiftedIconMap*>(::nfs::attrib::GameplayManager::Current());
        }
        cursor += sizeof(SpeedTrapRecord);
        end = reinterpret_cast<unsigned>(field_b0) + field_ac * sizeof(SpeedTrapRecord);
        if (cursor == 0 || cursor >= end) {
            return;
        }
    }
}

void GameplayManager::RefreshEngageTriggerIcons() {
    constexpr unsigned kEngageTrigger = 0x200;
    IconCursor cursor{reinterpret_cast<RuntimeIconEntry*>(race::GameplayObjectRegistry::MarkerHead()), kEngageTrigger};
    if (cursor.entry == nullptr) {
        return;
    }
    if ((cursor.entry->flags & kEngageTrigger) == 0) {
        race::Advance_5e1780(&cursor);
    }
    if (cursor.entry == nullptr) {
        return;
    }
    for (;;) {
        auto* const record = static_cast<IconKeyRecord*>(FindByTrimmedKey_5e2850(
            cursor.entry, reinterpret_cast<const unsigned*>(NFS_AT(rdata_008A3704)), 0));
        if (record != nullptr) {
            auto* registry = Global<IconRegistry*>(::nfs::race::PublishedRaceDatabase::Address());
            const unsigned key = record->attributes.Key();
            const auto* const collection = static_cast<const race::RaceParameters*>(
                reinterpret_cast<race::RaceDatabase*>(registry)->FindByCollectionKey(key));
            // Each identity callback can change the registry or claim a slot.
            registry = Global<IconRegistry*>(::nfs::race::PublishedRaceDatabase::Address());
            unsigned identity = collection->EventHash();
            const unsigned low = (ClaimSlot(registry, identity)->flags >> 1) & 1u;
            registry = Global<IconRegistry*>(::nfs::race::PublishedRaceDatabase::Address());
            identity = collection->EventHash();
            const unsigned high = (ClaimSlot(registry, identity)->flags >> 3) & 1u;
            UpdatePayload(cursor.entry, high != 0 && low == 0);
        }
        cursor.entry = cursor.entry->next;
        RuntimeIconEntry* const head = reinterpret_cast<RuntimeIconEntry*>(race::GameplayObjectRegistry::MarkerHead());
        if (cursor.entry == head) {
            return;
        }
        while ((cursor.entry->flags & kEngageTrigger) == 0) {
            cursor.entry = cursor.entry->next;
            if (cursor.entry == head) {
                return;
            }
        }
    }
}

}  // namespace nfs::attrib
