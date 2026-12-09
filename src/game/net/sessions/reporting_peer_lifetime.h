#pragma once

#include "game/net/sessions/reporting_session_state.h"

namespace nfs::net {

class ReportingPeerLifetime final {
public:
    // Typed clients supply the held peer separately; the session word remains
    // borrowed until after the resource-destruction callbacks.
    static unsigned Retire(ReportingSessionState*, ReportingPeerLink*)
        __attribute__((naked, noipa));
    // Native 85C120: peer in ESI, one cdecl session word, RET0/full EAX.
    static unsigned RetireEntry(ReportingSessionState*)
        __attribute__((naked, noipa));
    static unsigned CloseGame(ReportingPeerLink*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned CloseGameEntry() __attribute__((naked, noipa));
    static unsigned CloseVoice(ReportingSessionState*, ReportingPeerLink*)
        __attribute__((naked, noipa));
    static unsigned CloseVoiceEntry(ReportingSessionState*)
        __attribute__((naked, noipa));
    static unsigned RemoveAndCompact(ReportingSessionState*, ReportingPeerLink*, unsigned index)
        __attribute__((noipa, force_align_arg_pointer));
    // Native 85C1A0: peer EAX, session EBX, held index actualS4, RET0.
    static unsigned RemoveAndCompactEntry(unsigned index)
        __attribute__((naked, noipa));
private:
    static unsigned RetireIncoming(ReportingPeerLink*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned CloseVoiceIncoming(ReportingPeerLink*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
};

} // namespace nfs::net
