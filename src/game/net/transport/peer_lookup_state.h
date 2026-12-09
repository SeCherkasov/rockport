#pragma once
#include <cstddef>

namespace nfs::net {

// Offset view shared by request formatting and its state controller.
// Numeric state/status values retain the protocol's existing interpretation.
struct __attribute__((may_alias)) PeerLookupTransfer {
    void* volatile socket;
    unsigned char unk_004[0x110];
    volatile int state;
    unsigned unk_118;
    volatile int status;
    unsigned char unk_120[0x28];
    volatile unsigned timeout;
    unsigned unk_14c;
    volatile unsigned deadlineExpired;
    unsigned unk_154;
};
struct __attribute__((may_alias)) PeerLookupRecord {
    unsigned unk_000;
    void* volatile boundSocket;
    volatile unsigned address;
    volatile int advertisedPort;
    unsigned char unk_010[8];
    char session[0xa0];
    char host[0x20];
    volatile int serverPort;
    volatile int replyKind;
    PeerLookupTransfer transfer;
    volatile int state;
};
static_assert(offsetof(PeerLookupTransfer, state) == 0x114);
static_assert(offsetof(PeerLookupTransfer, status) == 0x11c);
static_assert(offsetof(PeerLookupTransfer, timeout) == 0x148);
static_assert(offsetof(PeerLookupTransfer, deadlineExpired) == 0x150);
static_assert(sizeof(PeerLookupTransfer) == 0x158);
static_assert(offsetof(PeerLookupRecord, boundSocket) == 0x4);
static_assert(offsetof(PeerLookupRecord, address) == 0x8);
static_assert(offsetof(PeerLookupRecord, advertisedPort) == 0xc);
static_assert(offsetof(PeerLookupRecord, session) == 0x18);
static_assert(offsetof(PeerLookupRecord, host) == 0xb8);
static_assert(offsetof(PeerLookupRecord, serverPort) == 0xd8);
static_assert(offsetof(PeerLookupRecord, replyKind) == 0xdc);
static_assert(offsetof(PeerLookupRecord, transfer) == 0xe0);
static_assert(offsetof(PeerLookupRecord, transfer) + offsetof(PeerLookupTransfer, timeout) == 0x228);
static_assert(offsetof(PeerLookupRecord, transfer) + offsetof(PeerLookupTransfer, deadlineExpired) == 0x230);
static_assert(offsetof(PeerLookupRecord, state) == 0x238);
static_assert(sizeof(PeerLookupRecord) == 0x23c);

}  // namespace nfs::net
