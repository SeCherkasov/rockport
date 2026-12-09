#pragma once

#include <cstddef>

namespace nfs::net {

struct LobbyOpponentReply {
    static constexpr unsigned OpponentCount = 8;
    static constexpr unsigned NameBytes = 0x14;

    char names[OpponentCount][NameBytes];
    unsigned char kind;
    unsigned char reserved[3];
    int status[OpponentCount];
    int time;
    int first[OpponentCount];
    int second[OpponentCount];
    unsigned char equal[OpponentCount];
    int third[OpponentCount];
    unsigned char fourth[OpponentCount];
};
static_assert(offsetof(LobbyOpponentReply, kind) == 0xa0);
static_assert(offsetof(LobbyOpponentReply, status) == 0xa4);
static_assert(offsetof(LobbyOpponentReply, time) == 0xc4);
static_assert(offsetof(LobbyOpponentReply, first) == 0xc8);
static_assert(offsetof(LobbyOpponentReply, second) == 0xe8);
static_assert(offsetof(LobbyOpponentReply, equal) == 0x108);
static_assert(offsetof(LobbyOpponentReply, third) == 0x110);
static_assert(offsetof(LobbyOpponentReply, fourth) == 0x130);
static_assert(sizeof(LobbyOpponentReply) == 0x138);

}  // namespace nfs::net
