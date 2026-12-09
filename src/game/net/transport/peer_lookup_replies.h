#pragma once
#include "game/net/transport/peer_lookup_protocol.h"

namespace nfs::net {

// Response processing for the peer lookup controller. These operations borrow
// the lookup record; target parsing and source reports own no lookup lifetime.
class PeerLookupReplies {
public:
    static int Parse(const char* text, void* lookup);
    static int ReportTargets(void* lookup, const char* text);
    static int ParseTarget(PeerReportTarget* target, const char* text);
    static int BindTarget(PeerLookupDatagramState* sender, const PeerReportTarget* target);
    static void SendReport(int port, PeerReportTarget* target, PeerLookupDatagramState* sender);
private:
    static int ParseIncoming(const char* text, void* originalRecord);
    static int ReportIncoming(void* original);
    static void SendReportIncoming(PeerReportTarget* target,
                                   PeerLookupDatagramState* sender,
                                   const volatile int* originalPort);
    friend int ParsePeerReplyEntry_863d90();
    friend int ReportPeerTargetsEntry_864210();
    friend void SendPeerSourceReportEntry_864140();
};

}  // namespace nfs::net
