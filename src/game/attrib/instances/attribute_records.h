#pragma once

#include "game/attrib/database/attribute_class.h"

namespace nfs::attrib {


// The description of a class as it sits in a chunk. Only what the constructor
// reads is named; the gaps are bytes it never touches.
struct ClassHeader {
    unsigned        key;                 // +0x00
    unsigned        collection_buckets;  // +0x04
    unsigned short  field_count;         // +0x08
    unsigned short  unknown_0a;
    ClassFieldDesc* fields;              // +0x0c
    unsigned short  instance_size;       // +0x10
    unsigned short  unknown_12;
    unsigned        rotate;              // +0x14  read whole, used as a word
    unsigned        default_buckets;     // +0x18
};

// The header of a collection as it sits in a chunk, 0x20 bytes, followed by a
// pool of dword type keys and then by the records.
//
// key_count is a count of keys, not a size in bytes. That is worth stating
// plainly because it looks like a size and reading it as one puts the record
// array four times too far along: the original computes the record base as
// `header + 0x20 + key_count * 4` at 0x004580C9, with the scale in the lea.
struct CollectionHeader {
    unsigned name_key;     // +0x00
    unsigned class_key;    // +0x04
    unsigned parent_key;   // +0x08
    unsigned buckets;      // +0x0c
    unsigned rotate;       // +0x10  read whole, used as a word
    unsigned record_count; // +0x14
    unsigned key_count;    // +0x18
    unsigned base;         // +0x1c
};

// One record of that array, twelve bytes. type_slot indexes the key pool that
// follows the header, not the database's table of value types — the type index
// an Entry ends up holding is looked up from the key the pool holds.
struct CollectionRecord {
    unsigned       key;        // +0x00
    unsigned       payload;    // +0x04
    unsigned short type_slot;  // +0x08
    unsigned char  flags;      // +0x0a
    unsigned char  unknown_0b;
};

static_assert(sizeof(CollectionHeader) == 0x20, "a collection header must be 32 bytes");
static_assert(offsetof(CollectionHeader, key_count) == 0x18);
static_assert(sizeof(CollectionRecord) == 12, "a collection record must be 12 bytes");
static_assert(offsetof(CollectionRecord, flags) == 0x0a);



}  // namespace nfs::attrib
