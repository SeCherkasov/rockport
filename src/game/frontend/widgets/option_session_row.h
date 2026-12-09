#pragma once

#include "game/frontend/widgets/option_text_datum.h"

namespace nfs::frontend {
// Borrowed server record prefix supplied by LockedElementAt_7908d0.
struct __attribute__((may_alias)) OptionSessionRecord {
    unsigned key;
    unsigned char unk_04[8];
    int flags;
    unsigned char unk_10[0x10];
    unsigned capacity;
    unsigned participants;
    char name[1];
};
struct __attribute__((may_alias)) OptionSessionDatum {
    OptionTextDatum text;
    unsigned key;
    char name[0x24];
    static OptionSessionDatum* Allocate();
};
static_assert(offsetof(OptionSessionRecord, flags) == 0xc);
static_assert(offsetof(OptionSessionRecord, capacity) == 0x20);
static_assert(offsetof(OptionSessionRecord, participants) == 0x24);
static_assert(offsetof(OptionSessionRecord, name) == 0x28);
static_assert(sizeof(OptionSessionDatum) == 0x40);
static_assert(offsetof(OptionSessionDatum, key) == 0x18);
static_assert(offsetof(OptionSessionDatum, name) == 0x1c);
}  // namespace nfs::frontend
