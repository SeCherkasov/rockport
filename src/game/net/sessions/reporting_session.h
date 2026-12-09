#pragma once

#include "core/original.h"
#include "game/net/link/reporting_runtime.h"
#include <cstddef>

namespace nfs::net {

struct __attribute__((may_alias)) ReportingSessionPeer {
    ReportingPeerRecord identity;
    unsigned char unk_88[4];
    unsigned short unk_8c;
    unsigned char unk_8e[6];
    unsigned short unk_94;
    unsigned char unk_96[0x12];
    int unk_a8;
    unsigned short kind;
    unsigned char unk_ae[2];

    // The formatted endpoint overwrites the last 0x20 bytes of identity.name.
    char* EndpointText() { return reinterpret_cast<char*>(this) + 0x68; }
};
static_assert(offsetof(ReportingSessionPeer, unk_8c) == 0x8c);
static_assert(offsetof(ReportingSessionPeer, unk_94) == 0x94);
static_assert(offsetof(ReportingSessionPeer, unk_a8) == 0xa8);
static_assert(offsetof(ReportingSessionPeer, kind) == 0xac);
static_assert(sizeof(ReportingSessionPeer) == 0xb0);

// Only the witnessed prefix is described; the variable peer slots follow it.
class __attribute__((may_alias)) ReportingSession final {
public:
    unsigned char unk_00[8];
    char requestName[0x20];
    unsigned short unk_28;
    unsigned char unk_2a[2];
    unsigned short kind;
    unsigned char unk_2e[6];
    void* transport;
    unsigned char unk_38[0x3c];
    char localName[0x20];
    unsigned char localBlock[0x40];
    int localPeerIndex;
    unsigned mode;
    unsigned char unk_dc[0x9c];
    int peerMode;
    unsigned char unk_17c[0x10];
    unsigned state;
    int peerCount;
    int peerCapacity;

    ReportingSessionPeer* Peer(unsigned index) {
        return reinterpret_cast<ReportingSessionPeer*>(
            reinterpret_cast<unsigned char*>(this) + 0x198 + index * 0xb0u);
    }
    static void NFS_REGPARM3 Publish(unsigned unusedEax, ReportingSession*)
        __attribute__((naked, noipa));
    static void PreparePeers(ReportingSession*, const ReportingPeerRecord*, int)
        __attribute__((naked, noipa));
    static int RefreshAddresses(ReportingSession*) __attribute__((naked, noipa));
    static int SetProperty(ReportingSession*, unsigned tag, int value,
                           unsigned unused, void* pointer)
        __attribute__((naked, noipa));
    static int ReadProperty(ReportingSession*, unsigned tag, void* output, int capacity)
        __attribute__((naked, noipa));
    static int OpenLocal(ReportingSession*, const ReportingPeerRecord*, int, unsigned)
        __attribute__((naked, noipa));
    static int OpenLocalAlternate(ReportingSession*, const ReportingPeerRecord*, int, unsigned)
        __attribute__((naked, noipa));
    static int OpenPaired(ReportingSession*, const ReportingPeerRecord*, int, unsigned)
        __attribute__((naked, noipa));
    static int OpenPairedAlternate(ReportingSession*, const ReportingPeerRecord*, int, unsigned)
        __attribute__((naked, noipa));
private:
    static unsigned long long PublishIncoming(ReportingSession*, unsigned)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned long long PrepareIncoming(volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static int RefreshIncoming(const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static int OpenIncoming(const volatile unsigned*, unsigned)
        __attribute__((noipa, force_align_arg_pointer));
    static int SetPropertyIncoming(const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static int ReadPropertyIncoming(const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
};
static_assert(offsetof(ReportingSession, requestName) == 8);
static_assert(offsetof(ReportingSession, unk_28) == 0x28);
static_assert(offsetof(ReportingSession, kind) == 0x2c);
static_assert(offsetof(ReportingSession, transport) == 0x34);
static_assert(offsetof(ReportingSession, localName) == 0x74);
static_assert(offsetof(ReportingSession, localBlock) == 0x94);
static_assert(offsetof(ReportingSession, localPeerIndex) == 0xd4);
static_assert(offsetof(ReportingSession, mode) == 0xd8);
static_assert(offsetof(ReportingSession, peerMode) == 0x178);
static_assert(offsetof(ReportingSession, state) == 0x18c);
static_assert(offsetof(ReportingSession, peerCount) == 0x190);
static_assert(offsetof(ReportingSession, peerCapacity) == 0x194);
static_assert(sizeof(ReportingSession) == 0x198);
} // namespace nfs::net
