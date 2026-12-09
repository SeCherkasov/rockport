#pragma once
#include <stddef.h>

namespace nfs::runtime {
// 7D3EB0 clears 0x90 bytes and copies guarded spans into these three fields.
// 7D4020 reloads optional field starts after each callback.
struct LocaleNameRecord {
    char language[0x40];
    char country[0x40];
    char codepage[0x10];
};
static_assert(offsetof(LocaleNameRecord, country) == 0x40);
static_assert(offsetof(LocaleNameRecord, codepage) == 0x80);
static_assert(sizeof(LocaleNameRecord) == 0x90);

// 7D3C70 reserves 0x94 bytes for the record; the final DWORD is not a field.
struct LocaleNameFrame {
    LocaleNameRecord record;
    unsigned char unk_90[4];
};
static_assert(sizeof(LocaleNameFrame) == 0x94);
}  // namespace nfs::runtime
