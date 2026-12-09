#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::net {

// The channel-zero callback subscription at 0x009B93E4. Only its observed
// prefix is described; the trailing byte has no established meaning.
struct __attribute__((packed, may_alias)) LobbyChannelSubscription {
    using Callback = unsigned(void* context);
    void* volatile channel;
    Callback* volatile callback;
    void* volatile context;
    volatile unsigned char unk_0c;

    static LobbyChannelSubscription* __attribute__((noipa, force_align_arg_pointer))
        Global();
    static unsigned __attribute__((noipa, force_align_arg_pointer)) DestroyGlobal();
    static int NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        Open(LobbyChannelSubscription* self);
    // Full native reply: the lobby pointer, zero, or the drain reply.
    static unsigned NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        Close(LobbyChannelSubscription* self);
    // Cdecl three-word callback; only actual S12 is read. The short native
    // body also retains the original callback argument POP into ECX.
    static unsigned __attribute__((naked, noipa)) NotifyEntry(
        void* unusedFirst, void* unusedSecond, LobbyChannelSubscription* self);
};
static_assert(offsetof(LobbyChannelSubscription, channel) == 0);
static_assert(offsetof(LobbyChannelSubscription, callback) == 4);
static_assert(offsetof(LobbyChannelSubscription, context) == 8);
static_assert(offsetof(LobbyChannelSubscription, unk_0c) == 12);
static_assert(sizeof(LobbyChannelSubscription) == 13);

struct LobbyChannelSubscriptionStorage {
    LobbyChannelSubscription subscription;
    unsigned char unused[0x23];
};
static_assert(sizeof(LobbyChannelSubscriptionStorage) == 0x30);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern LobbyChannelSubscriptionStorage lobbyChannelSubscriptionStorage
    __asm__("lobbyChannelSubscriptionStorage");
#endif

}  // namespace nfs::net
