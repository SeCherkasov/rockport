#include "game/net/transport/ipv4_socket_address.h"
#include "game/runtime/security_cookie_storage.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/string/numbers/integer_parser.h"
#include "game/net/transport/peer_lookup_replies.h"
#include "game/string/byte_string.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::net {

namespace {
struct __attribute__((may_alias)) ReplyFields {
    unsigned char unk_000[0x10];
    volatile unsigned address;
    volatile int port;
};
struct __attribute__((may_alias)) RecordArgument { void* volatile record; };
struct __attribute__((may_alias)) ReportArguments {
    void* volatile session;
    const char* volatile text;
};
struct ValueFrame { char value[0x20]; volatile unsigned cookie; };
struct TargetsFrame {
    volatile unsigned blockCount;
    PeerReportTarget target;
    volatile unsigned cookie;
};
static_assert(offsetof(ReplyFields, address) == 0x10);
static_assert(offsetof(ReplyFields, port) == 0x14);
static_assert(offsetof(ValueFrame, cookie) == 0x20);
static_assert(sizeof(ValueFrame) == 0x24);
static_assert(sizeof(PeerReportTarget) == 0x58);
static_assert(offsetof(TargetsFrame, target) == 4);
static_assert(offsetof(TargetsFrame, cookie) == 0x5c);
static_assert(sizeof(TargetsFrame) == 0x60);

const char* Hold(const char* text) {
    asm volatile("" : "+r"(text) :: "memory");
    return text;
}
void CopyLineValue(char* output, const char* equals) {
    const auto* source = reinterpret_cast<const volatile unsigned char*>(equals + 1);
    auto* destination = reinterpret_cast<volatile unsigned char*>(output);
    unsigned length = 0;
    while (length != 0x1f) {
        const unsigned char byte = *source;
        if (byte == '\r' || byte == '\n') break;
        destination[length++] = byte;
        ++source;
    }
    destination[length] = 0;
}
void CopyMatchedValue(char* output, const char* found) {
    if (const char* equals = ::nfs::str::bytes::Find(found, '=')) {
        CopyLineValue(output, equals);
    }
    // Missing '=' deliberately leaves the previous/raw frame bytes in place.
}
const char* NextBlock(const char* block) {
    const char* next = ::nfs::str::bytes::FindSubstring(block,
        reinterpret_cast<const char*>(NFS_AT(rdata_008B9128, 0x28)));
    if (next != nullptr) {
        auto* scan = reinterpret_cast<const volatile unsigned char*>(next);
        if (*scan == '\n') {
            do { ++scan; } while (*scan == '\n');
        }
        next = reinterpret_cast<const char*>(const_cast<const unsigned char*>(scan));
    }
    return next;
}
void SendReports(PeerReportTarget& target, int port, ReportArguments& arguments) {
    const int sends = target.sendCount;
    target.sent = 0;
    if (sends > 0) {
        do {
            PeerLookupReplies::SendReport(port, &target,
                static_cast<PeerLookupDatagramState*>(arguments.session));
            const unsigned next = target.sent + 1u;
            const int limit = target.sendCount;
            target.sent = next;
            if (static_cast<int>(next) >= limit) break;
        } while (true);
    }
}
}  // namespace

int PeerLookupReplies::ParseIncoming(const char* incomingText, void* originalRecord) {
    auto& argument = *static_cast<RecordArgument*>(originalRecord);
    ValueFrame frame;
    frame.cookie = ::nfs::runtime::ReadSecurityCookie();
    const char* const text = Hold(incomingText);
    int counted = 0;
    if (const char* found = ::nfs::str::bytes::FindSubstring(text,
            reinterpret_cast<const char*>(NFS_AT(rdata_008C8374)))) {
        CopyMatchedValue(frame.value, found);
        const unsigned address = IPv4SocketAddress::ParseWord(frame.value);
        auto& record = *static_cast<ReplyFields*>(argument.record);
        record.address = address;
        if (address != 0) counted = 1;
    }
    if (const char* found = ::nfs::str::bytes::FindSubstring(text,
            reinterpret_cast<const char*>(NFS_AT(rdata_008C8368)))) {
        CopyMatchedValue(frame.value, found);
        // Decimal parsing remains outside this reply owner.
        const int port = ::nfs::str::numbers::IntegerParser::Decimal32(frame.value);
        auto& record = *static_cast<ReplyFields*>(argument.record);
        record.port = port;
        ++counted;
    }
    const int answer = counted == 2 ? 1 : 0;
    ::nfs::runtime::StackCookie::CheckNative(frame.cookie);
    return answer;
}
int PeerLookupReplies::Parse(const char* text, void* lookup) {
    RecordArgument argument{lookup};
    return ParseIncoming(text, &argument);
}
int PeerLookupReplies::ReportIncoming(void* original) {
    auto& arguments = *static_cast<ReportArguments*>(original);
    TargetsFrame frame;
    frame.cookie = ::nfs::runtime::ReadSecurityCookie();
    const char* block = Hold(arguments.text);
    frame.blockCount = 1;
    int answer = 0;
    while (ParseTarget(&frame.target, block) != 0) {
        const int port = BindTarget(static_cast<PeerLookupDatagramState*>(arguments.session),
                                    &frame.target);
        if (port < 0) { answer = -1; break; }
        SendReports(frame.target, port, arguments);
        block = NextBlock(block);
        frame.blockCount = frame.blockCount + 1u;
    }
    ::nfs::runtime::StackCookie::CheckNative(frame.cookie);
    return answer;
}
int PeerLookupReplies::ReportTargets(void* lookup, const char* text) {
    ReportArguments arguments{lookup, text};
    return ReportIncoming(&arguments);
}
}  // namespace nfs::net
