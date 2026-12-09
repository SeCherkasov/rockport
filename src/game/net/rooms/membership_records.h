#pragma once

#include <cstddef>

namespace nfs::net {

// Binary records copied to retained roster storage. No implicit lifetime work.
struct RoomMemberRecord {
    int identifier;
    char name[0x10];
    unsigned flags;
    int unk_18;
    char unk_1c[0x84];

    static void __attribute__((force_align_arg_pointer))
        Read(RoomMemberRecord* record, const char* text);
};

struct LobbyMemberRecord {
    int identifier;
    int flags;
    char name[0x10];
    char unk_18[8];
    unsigned serviceAddress;
    int unk_24;
    char unk_28[0x84];
    char unk_ac[0x84];
    int unk_130;
    int unk_134;
    unsigned unk_138;
    int unk_13c;
    int unk_140;
    char rooms[4][0x24];
    int unk_1d4;
    int rank;
    char rankText[4];
    char serviceText[0x40];
    unsigned unk_220;
    int unk_224;
    char unk_228[0x14];
    char unk_23c[8];

    static void __attribute__((force_align_arg_pointer))
        Read(LobbyMemberRecord* record, const char* line);

private:
    static void ReadIdentityAndDetails(LobbyMemberRecord* record, const char* line);
    static void ReadRooms(LobbyMemberRecord* record, const char* line);
    static void ReadRankAndService(LobbyMemberRecord* record, const char* line);
};

static_assert(sizeof(RoomMemberRecord) == 0xa0);
static_assert(offsetof(RoomMemberRecord, name) == 4);
static_assert(offsetof(RoomMemberRecord, flags) == 0x14);
static_assert(offsetof(RoomMemberRecord, unk_1c) == 0x1c);
static_assert(sizeof(LobbyMemberRecord) == 0x244);
static_assert(offsetof(LobbyMemberRecord, serviceAddress) == 0x20);
static_assert(offsetof(LobbyMemberRecord, unk_28) == 0x28);
static_assert(offsetof(LobbyMemberRecord, unk_134) == 0x134);
static_assert(offsetof(LobbyMemberRecord, rooms) == 0x144);
static_assert(offsetof(LobbyMemberRecord, rank) == 0x1d8);
static_assert(offsetof(LobbyMemberRecord, rankText) == 0x1dc);
static_assert(offsetof(LobbyMemberRecord, serviceText) == 0x1e0);
static_assert(offsetof(LobbyMemberRecord, unk_220) == 0x220);
static_assert(offsetof(LobbyMemberRecord, unk_224) == 0x224);
static_assert(offsetof(LobbyMemberRecord, unk_23c) == 0x23c);

} // namespace nfs::net
