#pragma once

#include <cstddef>

namespace nfs::str {

// Records occupy eight-byte cells; their variable-length text starts at +6.
struct SharedStringRecord {
    unsigned short cellCount;
    unsigned short previousCells;
    unsigned short references;

    char* Text() { return reinterpret_cast<char*>(this) + 6; }
};
static_assert(sizeof(SharedStringRecord) == 6);
static_assert(offsetof(SharedStringRecord, cellCount) == 0);
static_assert(offsetof(SharedStringRecord, previousCells) == 2);
static_assert(offsetof(SharedStringRecord, references) == 4);

// Preserve the old 0x3c prefix view independently of the full table extent.
struct SharedStringPoolState {
    int cellCount;
    unsigned byteCount;
    unsigned char* arena;
    unsigned char lockStorage[0x20];
    unsigned usedBytes;
    int peakUsedBytes;
    unsigned stringCount;
    int peakStringCount;
};
static_assert(sizeof(SharedStringPoolState) == 0x3c);
static_assert(offsetof(SharedStringPoolState, cellCount) == 0x00);
static_assert(offsetof(SharedStringPoolState, byteCount) == 0x04);
static_assert(offsetof(SharedStringPoolState, arena) == 0x08);
static_assert(offsetof(SharedStringPoolState, lockStorage) == 0x0c);
static_assert(offsetof(SharedStringPoolState, usedBytes) == 0x2c);
static_assert(offsetof(SharedStringPoolState, peakUsedBytes) == 0x30);
static_assert(offsetof(SharedStringPoolState, stringCount) == 0x34);
static_assert(offsetof(SharedStringPoolState, peakStringCount) == 0x38);

struct SharedStringPool {
    SharedStringPoolState state;
    SharedStringRecord* buckets[0x800];
    unsigned char bucketCounts[0x800];
    SharedStringRecord* searchCursor;

    static SharedStringPool& Current();
    static void ReleaseCurrent(const char* text);
    void Initialize(unsigned byteCount);
    void Close();
    char* Allocate(const char* name);
    void Release(const char* text);
    int IndexOf(const void* record) const;
    char* TextAt(int index) const;
    void WalkRecords();

private:
    SharedStringRecord* ArenaEnd() const;
};
static_assert(offsetof(SharedStringPool, state) == 0x0000);
static_assert(offsetof(SharedStringPool, buckets) == 0x003c);
static_assert(offsetof(SharedStringPool, bucketCounts) == 0x203c);
static_assert(offsetof(SharedStringPool, searchCursor) == 0x283c);
static_assert(sizeof(SharedStringPool) == 0x2840);
static_assert(alignof(SharedStringPool) == 4);

}  // namespace nfs::str
