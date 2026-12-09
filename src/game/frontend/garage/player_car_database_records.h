#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::frontend {

// Borrowed views of the three tables in the existing FEPlayerCarDB image.
// Unobserved bytes keep their offsets and are not initialized by allocation.
struct __attribute__((may_alias)) PlayerCarRecord {
    void NFS_THISCALL RefreshFlags();
    unsigned VehicleCollectionKey() const volatile { return unk_08; }
    unsigned key;
    unsigned unk_04;
    unsigned unk_08;
    unsigned mask;
    unsigned char wideIndex;
    unsigned char careerIndex;
    unsigned char unk_12[2];
};

struct __attribute__((may_alias)) PlayerCarWideRow {
    unsigned unk_000[0x45];
    unsigned short unk_114;
    unsigned char unk_116[2];
    unsigned unk_118[8];
    unsigned unk_138[0x15];
    unsigned unk_18c;
    unsigned unk_190;
    unsigned char index;
    unsigned char unk_195[3];
};

struct __attribute__((may_alias)) PlayerCarCareerRow {
    unsigned char index;
    unsigned char unk_01;
    unsigned char unk_02;
    unsigned char unk_03;
    unsigned char state;
    unsigned char unk_05;
    unsigned char unk_06;
    unsigned char unk_07;
    unsigned short unk_08;
    unsigned char unk_0a[2];
    unsigned unk_0c;
    unsigned unk_10;
    unsigned short unk_14;
    unsigned short unk_16;
    unsigned short unk_18[8];
    unsigned short unk_28[8];
};

static_assert(sizeof(PlayerCarRecord) == 0x14);
static_assert(offsetof(PlayerCarRecord, key) == 0);
static_assert(offsetof(PlayerCarRecord, unk_04) == 0x4);
static_assert(offsetof(PlayerCarRecord, unk_08) == 0x8);
static_assert(offsetof(PlayerCarRecord, mask) == 0xc);
static_assert(offsetof(PlayerCarRecord, wideIndex) == 0x10);
static_assert(offsetof(PlayerCarRecord, careerIndex) == 0x11);
static_assert(sizeof(PlayerCarWideRow) == 0x198);
static_assert(offsetof(PlayerCarWideRow, unk_118) == 0x118);
static_assert(offsetof(PlayerCarWideRow, index) == 0x194);
static_assert(sizeof(PlayerCarCareerRow) == 0x38);
static_assert(offsetof(PlayerCarCareerRow, state) == 4);
static_assert(offsetof(PlayerCarCareerRow, unk_0c) == 0xc);
static_assert(offsetof(PlayerCarCareerRow, unk_18) == 0x18);
static_assert(offsetof(PlayerCarCareerRow, unk_28) == 0x28);

}  // namespace nfs::frontend
