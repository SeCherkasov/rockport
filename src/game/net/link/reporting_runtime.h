#pragma once

#include "core/original.h"
#include "game/net/legacy/reportingprefix.h"
#include <cstddef>

namespace nfs::net {
// The exact record submitted by the startup/reporting service. Strings and
// payload bytes remain inline; no ownership is transferred by submission.
struct ReportingPeerRecord {
    unsigned first;
    unsigned second;
    unsigned char block[0x40];
    char name[0x40];
};
static_assert(offsetof(ReportingPeerRecord, block) == 8);
static_assert(offsetof(ReportingPeerRecord, name) == 0x48);
static_assert(sizeof(ReportingPeerRecord) == 0x88);

class ReportingRuntime final {
public:
    static ReportingRuntimePrefix* Global();
    static unsigned LocalPeerWord();
    // Native 798BC0: held runtime ECX, no stack inputs, full EAX/RET0.
    static unsigned NFS_THISCALL Announce(ReportingRuntimePrefix*)
        __attribute__((naked, noipa));
    // The runtime is a borrowed prefix; these operations establish no extent
    // beyond the already observed five fields in ReportingRuntimePrefix.
    static unsigned NFS_THISCALL PeerCount(void* runtime);
    static void NFS_THISCALL SubmitLocalPeer(void* runtime, unsigned mode, unsigned unused)
        __attribute__((naked, noipa));
    static void NFS_THISCALL SubmitPairedPeer(
        void* runtime, const void* source, unsigned mode, unsigned unused)
        __attribute__((naked, noipa));
    static void NFS_THISCALL PostPeerRecord(void* runtime, const void* record)
        __attribute__((naked, noipa));

private:
    static unsigned AnnounceIncoming(ReportingRuntimePrefix*, unsigned incomingReply)
        __attribute__((noipa, force_align_arg_pointer));
    static void BuildLocalRecord(ReportingPeerRecord& record, bool offline);
    static void SubmitLocalIncoming(void*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static void SubmitPairedIncoming(void*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static void PostIncoming(void*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
};
} // namespace nfs::net
