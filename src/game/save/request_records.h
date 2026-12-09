#pragma once

#include <cstddef>

namespace nfs::save {

struct SaveFileEntry;

// These are alternative payload views, not additional storage in SaveRequest.
struct __attribute__((may_alias)) SaveHeaderRecord {
    unsigned value;
    unsigned status;
    unsigned triple[3];
};

struct __attribute__((may_alias)) SaveNameRecord {
    char name[0x40];
    unsigned metadata[4];

    unsigned Clear();
    char* Initialize(const char* source, const unsigned* extra);
};

struct __attribute__((may_alias)) SaveTableRecord {
    unsigned count;
    unsigned completed;
    unsigned mark;
    SaveFileEntry* records;
};

struct __attribute__((may_alias)) SaveRequestPair {
    const char* name;
    unsigned value;
};

struct __attribute__((may_alias)) SaveDeleteRecord {
    int kind;
    void* namedRecord;
    void* handle;
    int extra;
};

static_assert(sizeof(SaveHeaderRecord) == 0x14);
static_assert(sizeof(SaveNameRecord) == 0x50);
static_assert(offsetof(SaveNameRecord, metadata) == 0x40);
static_assert(sizeof(SaveTableRecord) == 0x10);
static_assert(offsetof(SaveTableRecord, records) == 0xc);
static_assert(sizeof(SaveRequestPair) == 8);
static_assert(sizeof(SaveDeleteRecord) == 0x10);
static_assert(offsetof(SaveDeleteRecord, handle) == 8);

}  // namespace nfs::save
