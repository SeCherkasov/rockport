#pragma once

#include <cstddef>

namespace nfs::frontend {

// The save-info allocation at 6CBE57 is 0x5C bytes. The final four field
// names come from MemoryCardImp writes. The prefix clear provider owns
// +00..+28; native 7F3EC3 clears the remaining twelve DWORDs.
struct __attribute__((may_alias)) MemoryCardSaveInfo {
    unsigned char unk_00[0x2c];
    unsigned unk_2c[8];
    unsigned field_4c;
    unsigned extraWord;
    unsigned modeWord;
    short* title;

    MemoryCardSaveInfo* Initialize();
    void Reset();
};
static_assert(sizeof(MemoryCardSaveInfo) == 0x5c);
static_assert(offsetof(MemoryCardSaveInfo, unk_2c) == 0x2c);
static_assert(offsetof(MemoryCardSaveInfo, field_4c) == 0x4c);
static_assert(offsetof(MemoryCardSaveInfo, extraWord) == 0x50);
static_assert(offsetof(MemoryCardSaveInfo, modeWord) == 0x54);
static_assert(offsetof(MemoryCardSaveInfo, title) == 0x58);

// MemoryCard's device-side save-info owner. The total device size is unknown.
// Witnesses: creation 6CBE40, release 6CBEE0, ignored-receiver prefix 6CBE20.
struct MemoryCardImp {
    unsigned char unk_00[0x8];
    MemoryCardSaveInfo* saveInfo;

    MemoryCardSaveInfo* CreateSaveInfo(unsigned mode, unsigned unused, unsigned extra);
    void ReleaseSaveInfo();
    // The original accepts null and never reads the receiver.
    static const char* Prefix(const MemoryCardImp* unused);

private:
    friend struct MemoryCardImpEntries;
    struct Construction;
    static void ConstructSaveInfo(void* payload);
    static void ReleaseUnconstructed(void* payload);
    MemoryCardSaveInfo* CreateSaveInfoBorrowed(
        const volatile unsigned& mode, const volatile unsigned& extra);
};
static_assert(offsetof(MemoryCardImp, saveInfo) == 0x8);
}  // namespace nfs::frontend
