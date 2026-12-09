#pragma once
#include <cstddef>
#include "core/original.h"

namespace nfs::net {
// 0x0050E0D0 clears five DWORDs; 0x0078E7D0 also writes the remaining seven.
struct PersonaEntry {
    unsigned field_00[5];
    unsigned field_14[7];
};
// 0x0051A2F0 and 0x00527F80 pass three entries, stride 0x30.
struct PersonaBlock {
    unsigned field_00[8];
    PersonaEntry field_20[3];
};
struct PersonaRecord {
    unsigned char field_00;
    unsigned char unk_01[15];
    PersonaBlock field_10;
    PersonaBlock field_c0;
    PersonaBlock field_170;
    unsigned field_220;

    // Native thiscall0 / thiscall1; LoadReply preserves the full -1/0 result.
    static void NFS_THISCALL ResetReply(PersonaRecord* record);
    static int NFS_THISCALL LoadReply(PersonaRecord* record, const char* text);

private:
    void ReadReplyName(const char* text);
    void ReadReplyStatistics(const char* text);
    void ReadReplyGameCount(const char* text);
};
static_assert(sizeof(PersonaEntry) == 0x30);
static_assert(offsetof(PersonaEntry, field_14) == 0x14);
static_assert(sizeof(PersonaBlock) == 0xb0);
static_assert(offsetof(PersonaBlock, field_20) == 0x20);
static_assert(offsetof(PersonaRecord, field_10) == 0x10);
static_assert(offsetof(PersonaRecord, field_c0) == 0xc0);
static_assert(offsetof(PersonaRecord, field_170) == 0x170);
static_assert(offsetof(PersonaRecord, field_220) == 0x220);
static_assert(sizeof(PersonaRecord) == 0x224);
}  // namespace nfs::net
