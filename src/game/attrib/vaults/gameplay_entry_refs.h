#pragma once

#include "game/attrib/collections/collection_handle.h"

#include <cstddef>

namespace nfs::attrib {

struct GameplayEntryReferences;

struct __attribute__((may_alias)) GameplayEntryReference {
    unsigned tag;
    GameplayEntryReferences* entry;
};

// The refresh operation uses only this prefix of each table's pointed record.
struct __attribute__((may_alias)) GameplayEntryReferences {
    unsigned unk_00;
    CollectionHandle collection;
    unsigned char flags;
    unsigned char unk_19;
    unsigned short referenceCount;
    GameplayEntryReference* references;
};

// These slots belong to the manager's open-addressed collection-key table.
struct __attribute__((may_alias)) GameplayEntryRefSlot {
    unsigned shiftedKey;
    GameplayEntryReferences* entry;
};

struct __attribute__((may_alias)) MilestoneTrackingState {
    unsigned collectionKey;
    unsigned valueBits;
    unsigned bestBits;
    unsigned flags;
};

static_assert(sizeof(GameplayEntryReference) == 8);
static_assert(sizeof(GameplayEntryRefSlot) == 8);
static_assert(offsetof(GameplayEntryReferences, collection) == 4);
static_assert(offsetof(GameplayEntryReferences, flags) == 0x18);
static_assert(offsetof(GameplayEntryReferences, referenceCount) == 0x1a);
static_assert(offsetof(GameplayEntryReferences, references) == 0x1c);
static_assert(sizeof(GameplayEntryReferences) == 0x20);
static_assert(sizeof(MilestoneTrackingState) == 0x10);
static_assert(offsetof(MilestoneTrackingState, flags) == 0xc);

}  // namespace nfs::attrib
