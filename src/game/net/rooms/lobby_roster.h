#pragma once

#include <cstddef>

namespace nfs::net {

// Borrowed 0x47-word roster value, copied intact when a name is first inserted.
// Presence updates share this storage with the room request builders.
struct __attribute__((may_alias)) LobbyRosterRecord {
    char name[0x21];
    char codeText[0x14];
    char presenceName[0x50];
    char title[0x29];
    char extra[0x40];
    unsigned char unk_ee[2];
    int statusNumber;
    char codeFirst;
    char codeSecond;
    char codeEnd;
    signed char show;
    unsigned flags;
    unsigned char unk_fc[0x20];

    static LobbyRosterRecord* Borrow(void* record) {
        return static_cast<LobbyRosterRecord*>(record);
    }
    static const LobbyRosterRecord* Borrow(const void* record) {
        return static_cast<const LobbyRosterRecord*>(record);
    }
};

static_assert(sizeof(LobbyRosterRecord) == 0x11c);
static_assert(offsetof(LobbyRosterRecord, codeText) == 0x21);
static_assert(offsetof(LobbyRosterRecord, presenceName) == 0x35);
static_assert(offsetof(LobbyRosterRecord, title) == 0x85);
static_assert(offsetof(LobbyRosterRecord, extra) == 0xae);
static_assert(offsetof(LobbyRosterRecord, statusNumber) == 0xf0);
static_assert(offsetof(LobbyRosterRecord, show) == 0xf7);
static_assert(offsetof(LobbyRosterRecord, flags) == 0xf8);

// The native entry takes the two destination pointers in EBX/EDI and three
// stack words. Typed callers use Split; NativeSplit retains that boundary.
struct LobbyResourceFields {
    static void __attribute__((noipa, force_align_arg_pointer))
        Split(char* first, char* second, const char* text,
              unsigned firstRoom, unsigned secondRoom);
    static void NativeSplit(char* first, char* second, const char* text,
                            unsigned firstRoom, unsigned secondRoom);
};

} // namespace nfs::net
