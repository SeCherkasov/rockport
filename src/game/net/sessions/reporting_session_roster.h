#pragma once

#include "game/net/sessions/reporting_session.h"

namespace nfs::net {

// Native 85BDA0 receives this borrowed tail of the session prefix in ECX.
struct __attribute__((may_alias)) ReportingPeerTablePrefix {
    volatile int count;
    volatile int capacity;
};
static_assert(sizeof(ReportingPeerTablePrefix) == 8);
static_assert(offsetof(ReportingSession, peerCapacity) -
              offsetof(ReportingSession, peerCount) == 4);

// The variable B0-byte peer roster following ReportingSession's prefix.
class ReportingSessionRoster final {
public:
    // Adds the roster offset even to a null or wrapping address, like the native entry.
    static ReportingPeerTablePrefix* LocateTable(const void* session)
        __attribute__((naked, noipa));
    static int FindPeerByName(ReportingSession*, const char*)
        __attribute__((naked, noipa));
    // Original 85BDA0: table in ECX, one borrowed name word, full EAX/RET0.
    static int FindPeerByNameEntry(const char*) __attribute__((naked, noipa));

    static unsigned Append(ReportingSession*, const ReportingPeerRecord*)
        __attribute__((naked, noipa));

    // Native entry: the destination peer is in EDX, followed by two cdecl words.
    static int InitializePeer(ReportingSession*, const ReportingPeerRecord*)
        __attribute__((naked, noipa));
private:
    static int FindIncoming(const ReportingPeerTablePrefix*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned AppendIncoming(const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static int InitializeIncoming(ReportingSessionPeer*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned InitializeAndRefresh(ReportingSession*, const ReportingPeerRecord*,
                                         ReportingSessionPeer*)
        __attribute__((naked, noipa));
};

} // namespace nfs::net
