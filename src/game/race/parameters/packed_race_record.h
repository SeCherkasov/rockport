#pragma once

#include <cstddef>

namespace nfs::race {

// Forty-eight-byte catalog record. Unknown fields keep their physical names;
// the catalog writer and array allocation establish the complete stride.
struct __attribute__((may_alias)) PackedRaceRecord {
    unsigned collectionKey;
    unsigned char unk_04[0x0a];
    unsigned short unk_0e;
    unsigned nameHash;
    unsigned eventHash;
    unsigned flags;
    float raceLengthMeters;
    short unk_20;
    unsigned short cashValue;
    unsigned short unk_24;
    unsigned short unk_26;
    unsigned char lapCount;
    unsigned char regionIndex;
    signed char unk_2a;
    unsigned char unk_2b;
    unsigned char boundsLowFirst;
    unsigned char boundsLowSecond;
    unsigned char boundsHighFirst;
    unsigned char boundsHighSecond;
};
static_assert(offsetof(PackedRaceRecord, unk_0e) == 0x0e);
static_assert(offsetof(PackedRaceRecord, nameHash) == 0x10);
static_assert(offsetof(PackedRaceRecord, eventHash) == 0x14);
static_assert(offsetof(PackedRaceRecord, flags) == 0x18);
static_assert(offsetof(PackedRaceRecord, raceLengthMeters) == 0x1c);
static_assert(offsetof(PackedRaceRecord, unk_20) == 0x20);
static_assert(offsetof(PackedRaceRecord, cashValue) == 0x22);
static_assert(offsetof(PackedRaceRecord, unk_24) == 0x24);
static_assert(offsetof(PackedRaceRecord, unk_26) == 0x26);
static_assert(offsetof(PackedRaceRecord, lapCount) == 0x28);
static_assert(offsetof(PackedRaceRecord, regionIndex) == 0x29);
static_assert(offsetof(PackedRaceRecord, unk_2a) == 0x2a);
static_assert(offsetof(PackedRaceRecord, boundsLowFirst) == 0x2c);
static_assert(offsetof(PackedRaceRecord, boundsLowSecond) == 0x2d);
static_assert(offsetof(PackedRaceRecord, boundsHighFirst) == 0x2e);
static_assert(offsetof(PackedRaceRecord, boundsHighSecond) == 0x2f);
static_assert(sizeof(PackedRaceRecord) == 0x30);

} // namespace nfs::race
