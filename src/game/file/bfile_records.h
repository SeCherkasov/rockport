#pragma once

#include <cstddef>

namespace nfs::file {

struct ListNode {
    ListNode* next;
    ListNode* prev;
};

// Known prefix of a cached backend record; it uses the same 0x40-byte pool.
struct CacheEntry {
    ListNode link;
    int refs;
    void* backend;
    int length;
    const char* name;
};

static_assert(sizeof(CacheEntry) == 0x18);
static_assert(offsetof(CacheEntry, refs) == 8);
static_assert(offsetof(CacheEntry, backend) == 0x0c);
static_assert(offsetof(CacheEntry, length) == 0x10);
static_assert(offsetof(CacheEntry, name) == 0x14);

struct ResidentFile {
    unsigned hash;
    unsigned offset;
    int length;
    int available;
    void* data;
};
static_assert(sizeof(ResidentFile) == 0x14);
static_assert(offsetof(ResidentFile, available) == 0x0c);
static_assert(offsetof(ResidentFile, data) == 0x10);

struct ResidentImage {
    ListNode link;
    unsigned unknown_08;
    int count;
};

static_assert(sizeof(ResidentImage) == 0x10);
static_assert(offsetof(ResidentImage, count) == 0x0c);

}  // namespace nfs::file
