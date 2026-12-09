#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::net {

// LobbyChat, as its methods read it. Offsets are from the bodies at
// 0x007902F0; the size is not known.
struct LobbyChat {
    struct __attribute__((may_alias)) Ring {
        void* next;
        void* previous;
    };
    // Queued room messages. Native receivers are not dereferenced.
    static int SendChatLine(LobbyChat*, const char*, const char*, unsigned, unsigned)
        __attribute__((noipa));
    static int SendRaceClock(LobbyChat*, int, unsigned, int) __attribute__((noipa));
    static int SendNumberedMessage(LobbyChat*, const char*, int, int) __attribute__((noipa));
    static int NFS_THISCALL SendChatLineEntry(LobbyChat*, unsigned, unsigned, unsigned, unsigned)
        __attribute__((naked, noipa));
    static int NFS_THISCALL SendRaceClockEntry(LobbyChat*, unsigned, unsigned, unsigned)
        __attribute__((naked, noipa));
    static int NFS_THISCALL SendNumberedMessageEntry(LobbyChat*, unsigned, unsigned, unsigned)
        __attribute__((naked, noipa));
    unsigned Destroy();
    static int NFS_THISCALL ListenChat(LobbyChat*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned NFS_THISCALL DestroyEntry(LobbyChat*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned DestroyGlobal()
        __attribute__((noipa, force_align_arg_pointer));
    unsigned char pad_0[0x10];
    void* field_10;
};
static_assert(sizeof(LobbyChat::Ring) == 8);
static_assert(offsetof(LobbyChat::Ring, next) == 0);
static_assert(offsetof(LobbyChat::Ring, previous) == 4);
static_assert(offsetof(LobbyChat, field_10) == 0x10);

}  // namespace nfs::net
