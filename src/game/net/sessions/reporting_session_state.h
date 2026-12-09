#pragma once
#include "game/net/legacy/reportingserviceprefix.h"
#include <cstddef>
namespace nfs::net {
struct __attribute__((may_alias)) ReportingChannelStatus {
    volatile int state;
    volatile unsigned short port;
    volatile unsigned short requested;
};
struct __attribute__((may_alias)) ReportingPeerLink {
    volatile int result;
    volatile int repeatedResult;
    unsigned char unk_008[0x40];
    char name[0x40];
    ReportingChannelStatus game;
    ReportingChannelStatus voice;
    unsigned char unk_098[0x18];
};
using ReportingNotice = void(void*, int*, void*);
struct __attribute__((may_alias)) ReportingSessionState {
    ReportingNotice* volatile notice;
    void* volatile context;
    char title[0x20];
    volatile int gamePort;
    volatile unsigned channelMask;
    unsigned unk_030;
    void* volatile transport;
    void* volatile peer;
    char host[0x30];
    void* volatile voice;
    volatile int ownsVoice;
    char name[0x20];
    volatile unsigned setup[16];
    volatile int selfIndex;
    volatile unsigned nonce;
    volatile unsigned voicePeriod;
    volatile unsigned tickMultiplier;
    unsigned char unk_0e4[0x8c];
    volatile unsigned pendingClose;
    volatile unsigned wantsPeer;
    unsigned unk_178;
    volatile int dispatching;
    unsigned unk_180;
    volatile int gameSocket;
    volatile int voiceSocket;
    unsigned unk_18c;
    volatile int linkCount;
    volatile int period;
    ReportingPeerLink links[1];

    void DispatchNotice(int* record, void* callbackContext) {
        dispatching = 1;
        notice(this, record, callbackContext);
        dispatching = 0;
    }
};
static_assert(sizeof(ReportingChannelStatus) == 8);
static_assert(offsetof(ReportingPeerLink, name) == 0x48);
static_assert(offsetof(ReportingPeerLink, game) == 0x88);
static_assert(offsetof(ReportingPeerLink, voice) == 0x90);
static_assert(sizeof(ReportingPeerLink) == 0xb0);
static_assert(offsetof(ReportingSessionState, transport) == 0x34);
static_assert(offsetof(ReportingSessionState, peer) == 0x38);
static_assert(offsetof(ReportingSessionState, voice) == 0x6c);
static_assert(offsetof(ReportingSessionState, name) == 0x74);
static_assert(offsetof(ReportingSessionState, setup) == 0x94);
static_assert(offsetof(ReportingSessionState, selfIndex) == 0xd4);
static_assert(offsetof(ReportingSessionState, nonce) == 0xd8);
static_assert(offsetof(ReportingSessionState, voicePeriod) == 0xdc);
static_assert(offsetof(ReportingSessionState, tickMultiplier) == 0xe0);
static_assert(offsetof(ReportingSessionState, pendingClose) == 0x170);
static_assert(offsetof(ReportingSessionState, wantsPeer) == 0x174);
static_assert(offsetof(ReportingSessionState, dispatching) == 0x17c);
static_assert(offsetof(ReportingSessionState, gameSocket) == 0x184);
static_assert(offsetof(ReportingSessionState, voiceSocket) == 0x188);
static_assert(offsetof(ReportingSessionState, linkCount) == 0x190);
static_assert(offsetof(ReportingSessionState, period) == 0x194);
static_assert(offsetof(ReportingSessionState, links) == 0x198);
static_assert(sizeof(ReportingSessionState) == sizeof(ReportingServicePrefix));
}  // namespace nfs::net
