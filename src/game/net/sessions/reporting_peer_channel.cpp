#include "game/net/sessions/reporting_sessions.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/net/sessions/reporting_session_state.h"
#include "game/net/transport/peer_lookup_controller.h"
#include "game/net/transport/peer_lookup_sessions.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::net {
namespace {
struct __attribute__((may_alias)) OpenArguments { volatile int index; volatile int kind; };
struct OpenFrame { int port; int notice[4]; char name[0x40]; volatile unsigned cookie; };
static_assert(sizeof(OpenArguments) == 8);
static_assert(offsetof(OpenFrame, name) == 0x14);
static_assert(offsetof(OpenFrame, cookie) == 0x54);
static_assert(sizeof(OpenFrame) == 0x58);
void CheckFrame(const OpenFrame& frame) {
    runtime::StackCookie::Check(frame.cookie);
}
bool CanOpen(const ReportingSessionState& self, int kind) {
    const unsigned address = NFS_AT(data_0090D4D0) + static_cast<unsigned>(kind) * 4u;
    const unsigned mask = *reinterpret_cast<const volatile unsigned*>(address);
    if ((self.channelMask & mask) == 0) return false;
    for (int i = 0; i < self.linkCount; ++i) {
        const unsigned address = reinterpret_cast<unsigned>(&self) + 0x198u +
            static_cast<unsigned>(i) * 0xb0u;
        const auto& link = *reinterpret_cast<const ReportingPeerLink*>(address);
        if (link.game.state == 1 || link.voice.state == 1) return false;
    }
    return true;
}
void BeginOpen(ReportingSessionState& self, const ReportingPeerLink& link,
               int index, int kind, OpenFrame& frame) {
    const unsigned label = NFS_AT(rdata_008C7AA0) + static_cast<unsigned>(kind) * 5u;
    ReportingSessions::BuildPeerChannelName(self, link, frame.name, sizeof frame.name,
        index, reinterpret_cast<const char*>(label));
    const int socket = kind == 0 ? self.gameSocket : self.voiceSocket;
    if (socket != 0) PeerLookupController::Attach(self.peer, socket, frame.name);
    else if (kind == 0) {
        const int port = self.gamePort;
        PeerLookupController::Restart(self.peer, port, frame.name);
    } else PeerLookupController::Restart(self.peer, 0x1770, frame.name);
}
void PublishClose(ReportingSessionState& self, ReportingChannelStatus& status,
                  ReportingPeerLink& link, OpenArguments& arguments, int heldKind,
                  int closed, OpenFrame& frame) {
    // Close writes the original kind cell; the notice retains the initial kind.
    const int before = status.state;
    if (closed > 0) {
        const int result = arguments.kind;
        const unsigned short port = static_cast<unsigned short>(frame.port);
        link.repeatedResult = result;
        link.result = result;
        status.port = port;
        status.state = 0;
    } else status.state = 5;
    const int after = status.state;
    if (before != after) {
        const int index = arguments.index;
        void* const context = self.context;
        frame.notice[0] = index;
        frame.notice[1] = heldKind;
        frame.notice[2] = before;
        frame.notice[3] = after;
        self.DispatchNotice(frame.notice, context);
    }
}

void NotifyChangedValue(const volatile int* extra, ReportingSessionState* session,
                        int next, int previous, int tag)
    __attribute__((noipa, force_align_arg_pointer));
void NotifyChangedValue(const volatile int* extra, ReportingSessionState* session,
                        int next, int previous, int tag) {
    void* const context = session->context;
    int notice[4] = {tag, *extra, next, previous};
    session->DispatchNotice(notice, context);
}
}  // namespace

// ESI owns the callback, EAX/ECX hold the two values, EDX holds the tag.
void __attribute__((naked, noipa)) NotifyChangedValueEntry(int) {
    asm volatile(
        "cmp %%eax,%%ecx\n\tje 1f\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "lea 20(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $20,%%esp\n\t.cfi_adjust_cfa_offset -20\n\t1: ret"
        : : [body] "i"(&NotifyChangedValue) : "memory", "cc");
}
void ReportingSessions::OpenIncoming(void* session, void* incomingStatus,
                                     void* incomingLink, void* originalArguments) {
    // Native local layout: port, four notice words, name, then the saved cookie.
    OpenFrame frame;
    frame.cookie = runtime::StackCookie::Capture();
    auto& arguments = *static_cast<OpenArguments*>(originalArguments);
    const int kind = arguments.kind;
    asm volatile("" : "+r"(session), "+r"(incomingStatus), "+r"(incomingLink) :: "memory");
    auto& self = *static_cast<ReportingSessionState*>(session);
    auto& status = *static_cast<ReportingChannelStatus*>(incomingStatus);
    auto& link = *static_cast<ReportingPeerLink*>(incomingLink);
    if (!CanOpen(self, kind)) { CheckFrame(frame); return; }
    status.requested = 1;
    void* const peer = self.peer;
    if (PeerLookupController::ReadProperty(peer, 0x69646c65u) != 0) {
        const int index = arguments.index;
        BeginOpen(self, link, index, kind, frame);
    } else {
        PeerLookupController::Advance(self.peer);
        const int closed = PeerLookupSessions::Close(self.peer,
            const_cast<int*>(&arguments.kind), &frame.port);
        if (closed != 0) PublishClose(self, status, link, arguments, kind, closed, frame);
    }
    CheckFrame(frame);
}
void ReportingSessions::OpenPeer(void* session, void* status, void* link,
                                int index, int kind) {
    OpenArguments arguments{index, kind};
    OpenIncoming(session, status, link, &arguments);
}
}  // namespace nfs::net

NFS_BIND_CODE(0x0085c210, nfs::net::NotifyChangedValueEntry);
NFS_DIAGNOSTIC_CODE(0x0085c210, nfs::net::NotifyChangedValueEntry);
