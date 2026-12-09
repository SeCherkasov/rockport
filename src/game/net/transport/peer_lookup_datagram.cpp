#include "game/net/transport/ipv4_socket_address.h"
#include "game/runtime/security_cookie_storage.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/string/formatting/formatter.h"
#include "game/net/transport/socketrecordprefix.h"
#include "game/net/transport/peer_lookup_replies.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
namespace {
struct DatagramAddress { unsigned char bytes[0x10]; };
struct BindFrame { DatagramAddress address; volatile unsigned cookie; };
struct ReportFrame {
    DatagramAddress address;
    char text[0x80];
    volatile unsigned cookie;
};
static_assert(offsetof(BindFrame, cookie) == 0x10);
static_assert(sizeof(BindFrame) == 0x14);
static_assert(offsetof(ReportFrame, text) == 0x10);
static_assert(offsetof(ReportFrame, cookie) == 0x90);
static_assert(sizeof(ReportFrame) == 0x94);
template<class T> T* Hold(T* value) {
    asm volatile("" : "+r"(value) :: "memory");
    return value;
}
void PrepareBindAddress(DatagramAddress& address, int port,
                        const PeerReportTarget& target, PeerLookupDatagramState& sender) {
    auto* out = static_cast<volatile unsigned char*>(address.bytes);
    out[0] = 2;
    for (unsigned i = 1; i != 0x10; ++i) out[i] = 0;
    unsigned char low;
    if (port != -1) {
        // Native takes the low BYTE afresh after initializing the sockaddr.
        low = *reinterpret_cast<const volatile unsigned char*>(&target.sourcePort);
        out[2] = static_cast<unsigned char>(static_cast<unsigned>(port) >> 8);
    } else {
        const unsigned counter = sender.portCounter;
        out[2] = static_cast<unsigned char>(counter >> 8);
        sender.portCounter = counter + 1u;
        low = static_cast<unsigned char>(counter + 1u);
        sender.portCounter = counter + 2u;
    }
    out[3] = low;
}
unsigned TextBytes(const char* text) {
    // The native report scans BYTEs, including the terminating NUL once.
    const auto* bytes = reinterpret_cast<const volatile unsigned char*>(text);
    unsigned length = 0;
    while (bytes[length] != 0) ++length;
    return length;
}
}  // namespace

int PeerLookupReplies::BindTarget(PeerLookupDatagramState* incomingSender,
                                 const PeerReportTarget* incomingTarget) {
    BindFrame frame;
    frame.cookie = ::nfs::runtime::ReadSecurityCookie();
    auto& sender = *Hold(incomingSender);
    const auto& target = *Hold(incomingTarget);
    void* const current = sender.socket;
    if (current != nullptr && current != sender.spareSocket) {
        SocketRecordPrefix::ShutdownDirections(reinterpret_cast<SocketRecordPrefix*>(current), 2);
        SocketRecordPrefix::Close(reinterpret_cast<SocketRecordPrefix*>(sender.socket));
        sender.socket = nullptr;
    }
    void* const spare = sender.spareSocket;
    int answer = -1;
    bool reuse = false;
    if (spare != nullptr) {
        const int desiredPort = target.sourcePort;
        const int advertisedPort = sender.advertisedPort;
        reuse = desiredPort == advertisedPort;
    }
    if (reuse) {
        sender.socket = spare;
    } else {
        void* const socket = SocketRecordPrefix::Open(2, 2, 0);
        sender.socket = socket;
        if (socket == nullptr) {
            ::nfs::runtime::StackCookie::CheckNative(frame.cookie);
            return answer;
        }
        const int port = target.sourcePort;
        PrepareBindAddress(frame.address, port, target, sender);
        SocketRecordPrefix::BindLocal(static_cast<SocketRecordPrefix*>(socket), &frame.address, 0x10);
    }
    SocketRecordPrefix::Query(static_cast<SocketRecordPrefix*>(sender.socket), 0x62696e64u, &frame.address, 0x10);
    const auto* bytes = static_cast<const volatile unsigned char*>(frame.address.bytes);
    const unsigned high = bytes[2];
    const unsigned low = bytes[3];
    answer = static_cast<int>((high << 8) | low);
    ::nfs::runtime::StackCookie::CheckNative(frame.cookie);
    return answer;
}

void PeerLookupReplies::SendReportIncoming(PeerReportTarget* incomingTarget,
        PeerLookupDatagramState* incomingSender, const volatile int* originalPort) {
    ReportFrame frame;
    frame.cookie = ::nfs::runtime::ReadSecurityCookie();
    auto& target = *Hold(incomingTarget);
    auto& sender = *Hold(incomingSender);
    auto* peer = static_cast<volatile unsigned char*>(frame.address.bytes);
    const unsigned char lowPort =
        *reinterpret_cast<const volatile unsigned char*>(&target.port);
    const unsigned address = target.address;
    for (unsigned i = 4; i != 8; ++i) peer[i] = 0;
    peer[7] = static_cast<unsigned char>(address);
    peer[6] = static_cast<unsigned char>(address >> 8);
    peer[5] = static_cast<unsigned char>(address >> 16);
    peer[4] = static_cast<unsigned char>(address >> 24);
    const int toPort = target.port;
    peer[2] = peer[3] = 0;
    peer[2] = static_cast<unsigned char>(static_cast<unsigned>(toPort) >> 8);
    const unsigned sent = target.sent;
    const char* const tag = target.tag;
    const int port = *originalPort;
    peer[3] = lowPort;
    const unsigned ownAddress = sender.address;
    peer[0] = 2;
    peer[1] = 0;
    for (unsigned i = 8; i != 0x10; ++i) peer[i] = 0;
    const char* const dotted = IPv4SocketAddress::FormatHostWord(ownAddress);
    ::nfs::str::format::PrintfFormatter::PrintBuffer(frame.text,
        reinterpret_cast<const char*>(NFS_AT(rdata_008C83B0)), dotted, port, tag,
        static_cast<int>(sent));
    const unsigned length = TextBytes(frame.text) + 1u;
    SocketRecordPrefix::SendPacket(
        reinterpret_cast<SocketRecordPrefix*>(sender.socket), reinterpret_cast<unsigned char*>(frame.text),
                     static_cast<int>(length), 0, &frame.address, 0x10);
    ::nfs::runtime::StackCookie::CheckNative(frame.cookie);
}
void PeerLookupReplies::SendReport(int port, PeerReportTarget* target,
                                  PeerLookupDatagramState* sender) {
    volatile int originalPort = port;
    SendReportIncoming(target, sender, &originalPort);
}
}  // namespace nfs::net
