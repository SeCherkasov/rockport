#include "game/attrib/database/current_database.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/attrib/vaults/gameplay_entry_refs.h"
#include "game/attrib/vaults/gameplay_key_detail.h"

#include "core/hash.h"
#include "core/original.h"
#include "game/attrib/database/attribute_class.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/attrib/instances/default_value.h"
#include "game/string/string.h"
#include "platform/runtime_cleanup.h"
#include "game/attrib/original_data/objects.h"

namespace nfs::attrib {
namespace {

constexpr unsigned kStreamNames = 0x916e0e78u;

struct ReferenceWalk {
    GameplayManager* manager;
    GameplayEntryReferences* output;
    CollectionHandle* source;
    EntryCursor cursor;
    bool cursorArmed;
};

void ReleaseCursor(void* payload) {
    auto& walk = *static_cast<ReferenceWalk*>(payload);
    if (walk.cursorArmed) {
        walk.cursorArmed = false;
        walk.cursor.Release();
    }
}

const unsigned* CursorWord(EntryCursor& cursor, int index) {
    void* value = cursor.value;
    if (value == nullptr) {
        value = cursor.ValuePointer(index);
    } else if (index != 0) {
        value = nullptr;
    }
    return static_cast<const unsigned*>(value != nullptr ? value : DefaultValuePtr(4));
}

ClassFieldDesc* FindField(Class* object, unsigned key) {
    Class* const description = object->self;
    ClassFieldDesc* const first = description->fields;
    ClassFieldDesc* const last = first + description->field_count;
    ClassFieldDesc* const found = ClassFieldDesc::LowerBound(first, last, &key);
    return reinterpret_cast<unsigned>(found) < reinterpret_cast<unsigned>(last)
        ? found : nullptr;
}

void WalkReferences(void* payload) {
    auto& walk = *static_cast<ReferenceWalk*>(payload);
    CollectionIter iterator;
    walk.source->Begin(&iterator);
    while (iterator.key != 0) {
        const unsigned key = iterator.key;
        walk.source->FindCursor(&walk.cursor, key);
        // Original5e4269 arms only after FindCursor returns.
        walk.cursorArmed = true;
        if (key != kStreamNames && walk.cursor.HasEntry()) {
            // The database is captured before TypeKey's own database reads.
            auto* const root = CurrentDatabase();
            ValueType* const type = root->FindValueType(walk.cursor.TypeKey());
            const char* const wantedType = reinterpret_cast<const char*>(NFS_AT(rdata_008A3A04));
            if (str::Compare(type->name, wantedType) == 0) {
                GameplayManager& manager = *walk.manager;
                ClassFieldDesc* const field = FindField(manager.VaultClass(), walk.cursor.entry->key);
                const int count = (field->flags & kFieldFlagArray) != 0
                    ? static_cast<int>(walk.cursor.Count()) : 1;
                for (int index = 0; index < count; ++index) {
                    const unsigned wanted = *CursorWord(walk.cursor, index)
                        >> (manager.field_60 & 31u);
                    auto* const slots = static_cast<GameplayEntryRefSlot*>(manager.raceData);
                    const unsigned mask = manager.field_70;
                    unsigned slot = wanted & mask;
                    unsigned probes = 0;
                    for (;;) {
                        if (slots[slot].shiftedKey == wanted) {
                            GameplayEntryReferences* const found = slots[slot].entry;
                            if (found != nullptr) {
                                const unsigned shift = GameplayManager::Current()->unk_5c;
                                const unsigned tag = ((key >> (shift & 31u)) << 8)
                                    | static_cast<unsigned char>(index);
                                const unsigned short count = walk.output->referenceCount;
                                GameplayEntryReference* const target = walk.output->references + count;
                                walk.output->referenceCount = static_cast<unsigned short>(count + 1u);
                                target->tag = tag;
                                target->entry = found;
                            }
                            break;
                        }
                        slot = (slot + 1u) & mask;
                        ++probes;
                        // This limit is read at each probe, as in5e4339.
                        if (probes > manager.field_74) {
                            break;
                        }
                    }
                }
            }
        }
        ReleaseCursor(payload);
        iterator.Advance();
    }
}

}  // namespace

void GameplayManager::CollectCollectionKeyRefs(GameplayManager* manager,
                                               GameplayEntryReferences* output,
                                               CollectionHandle* source) {
    ReferenceWalk walk;
    walk.manager = manager;
    walk.output = output;
    walk.source = source;
    walk.cursorArmed = false;
    platform::RunWithRuntimeCleanup(WalkReferences, ReleaseCursor, &walk);
}

void GameplayManager::CollectStreamNames(GameplayManager* manager,
                                         GameplayEntryReferences* output) {
    CollectionHandle* const source = &output->collection;
    unsigned index = 0;
    // The registered count provider retains its own native cursor cleanup.
    if (ValueCount<kStreamNames>(source) == 0) {
        return;
    }
    do {
        void* value = source->ValuePointer(kStreamNames, static_cast<int>(index));
        if (value == nullptr) {
            value = DefaultValuePtr(4);
        }
        const unsigned wanted = *static_cast<const unsigned*>(value)
            >> (manager->field_60 & 31u);
        const unsigned limit = manager->field_74;
        auto* const slots = static_cast<GameplayEntryRefSlot*>(manager->raceData);
        const unsigned mask = manager->field_70;
        unsigned slot = wanted & mask;
        unsigned probes = 0;
        GameplayEntryReferences* found = nullptr;
        for (;;) {
            if (slots[slot].shiftedKey == wanted) {
                found = slots[slot].entry;
                break;
            }
            slot = (slot + 1u) & mask;
            ++probes;
            if (probes > limit) {
                break;
            }
        }
        if (found != nullptr) {
            const char* const name = *reinterpret_cast<const char* const*>(found->collection.base);
            const unsigned hash = HashString(detail::GameplayBaseName(name));
            const unsigned shift = GameplayManager::Current()->unk_5c;
            const unsigned tag = (hash >> (shift & 31u)) << 8;
            GameplayEntryReference* const pairs = output->references;
            const unsigned count = output->referenceCount;
            GameplayEntryReference* const target = pairs + count;
            output->referenceCount = static_cast<unsigned short>(count + 1u);
            target->tag = tag;
            target->entry = found;
        }
        ++index;
    } while (index < ValueCount<kStreamNames>(source));
}

}  // namespace nfs::attrib
