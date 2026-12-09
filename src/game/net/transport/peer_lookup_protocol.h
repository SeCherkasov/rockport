#pragma once
#include <cstddef>

namespace nfs::net {

// Target block and the datagram prefix borrowed by the peer reply protocol.
struct __attribute__((may_alias)) PeerReportTarget {
    volatile unsigned sent;
    volatile int sendCount;
    volatile unsigned address;
    volatile int port;
    volatile int sourcePort;
    volatile int keyIndex;
    char tag[0x40];
};
struct __attribute__((may_alias)) PeerLookupDatagramState {
    void* volatile socket;
    void* volatile spareSocket;
    volatile unsigned address;
    volatile int advertisedPort;
    unsigned char unk_010[0x224];
    volatile unsigned portCounter;
};
static_assert(offsetof(PeerReportTarget, sendCount) == 4);
static_assert(offsetof(PeerReportTarget, address) == 8);
static_assert(offsetof(PeerReportTarget, port) == 0xc);
static_assert(offsetof(PeerReportTarget, sourcePort) == 0x10);
static_assert(offsetof(PeerReportTarget, keyIndex) == 0x14);
static_assert(offsetof(PeerReportTarget, tag) == 0x18);
static_assert(sizeof(PeerReportTarget) == 0x58);
static_assert(offsetof(PeerLookupDatagramState, spareSocket) == 4);
static_assert(offsetof(PeerLookupDatagramState, address) == 8);
static_assert(offsetof(PeerLookupDatagramState, advertisedPort) == 0xc);
static_assert(offsetof(PeerLookupDatagramState, portCounter) == 0x234);
static_assert(sizeof(PeerLookupDatagramState) == 0x238);

}  // namespace nfs::net
