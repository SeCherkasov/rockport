#pragma once

#include "game/net/sessions/reporting_session_state.h"

namespace nfs::net {

class ReportingPeerCompletion final {
public:
    static unsigned ReportResult(int code, ReportingChannelStatus*, ReportingSessionState*)
        __attribute__((noipa, force_align_arg_pointer));
    // Native 85C070: code EAX, channel status ESI, session EDI, RET0.
    static unsigned ReportResultEntry() __attribute__((naked, noipa));
};

} // namespace nfs::net
