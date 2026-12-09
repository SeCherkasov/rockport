#pragma once

#include <cstddef>

namespace nfs::frontend {

// 0x007A1990 selects the profile pointer at +0x10/+0x14 only after
// testing player in 0..1. 0x007416E1 reads the same first pointer.
struct FrontendProfileSlotsPrefix {
    unsigned char pad_0[0x10];
    unsigned char* profiles_10[2];
};

// 0x0056DBE0 returns an entry of stride 0x18. Its DWORD +0x10 is
// passed to the car-record lookup at 0x007416E4..0x007416F0.
struct FrontendEntryRecordPrefix {
    unsigned char pad_0[0x10];
    unsigned field_10;
};

// 0x0056ECC0 compares the first DWORD of records of stride 0x14.
// 0x00741702 reads the customization index as one BYTE at +0x10.
struct PlayerCarRecordPrefix {
    unsigned field_0;
    unsigned char pad_4[0x0c];
    unsigned char field_10;
};

static_assert(offsetof(FrontendProfileSlotsPrefix, profiles_10) == 0x10);
static_assert(offsetof(FrontendEntryRecordPrefix, field_10) == 0x10);
static_assert(offsetof(PlayerCarRecordPrefix, field_0) == 0x0);
static_assert(offsetof(PlayerCarRecordPrefix, field_10) == 0x10);

}  // namespace nfs::frontend
