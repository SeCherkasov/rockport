#include "game/net/transport/ipv4_socket_address.h"
#include "game/runtime/security_cookie_storage.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/string/numbers/integer_parser.h"
#include "game/net/transport/peer_reply_fields.h"
#include "game/net/transport/peer_lookup_replies.h"
#include "game/string/byte_string.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
namespace {
struct TargetValueFrame { char value[0x40]; volatile unsigned cookie; };
static_assert(offsetof(TargetValueFrame, cookie) == 0x40);
static_assert(sizeof(TargetValueFrame) == 0x44);
int ReadKey(unsigned key, const char* text, char* value) {
    return PeerReplyFields::Read(
        reinterpret_cast<const char*>(key), 0x40, text, value, 1);
}
bool MatchesKey(unsigned key, const char* text, char* value, PeerReportTarget& target) {
    const int index = ReadKey(key, text, value);
    const int expected = target.keyIndex;
    return index == expected;
}
int Number(const char* value) {
    // Decimal parsing remains owned by the accepted IntegerParser.
    return ::nfs::str::numbers::IntegerParser::Decimal32(value);
}
}  // namespace

int PeerLookupReplies::ParseTarget(PeerReportTarget* incomingTarget, const char* incomingText) {
    TargetValueFrame frame;
    frame.cookie = ::nfs::runtime::ReadSecurityCookie();
    asm volatile("" : "+r"(incomingTarget), "+r"(incomingText) :: "memory");
    int found = 0;
    if (incomingText != nullptr) {
        auto& target = *incomingTarget;
        const char* const text = incomingText;
        target.sourcePort = -1;
        target.keyIndex = -1;
        target.sent = 0;
        const int index = ReadKey(NFS_AT(rdata_008C83A4), text, frame.value);
        target.keyIndex = index;
        if (index >= 0) {
            const unsigned address = IPv4SocketAddress::ParseWord(frame.value);
            target.address = address;
            if (address != 0) found = 1;
        }
        if (MatchesKey(NFS_AT(rdata_008C8398), text, frame.value, target)) {
            const int port = Number(frame.value);
            target.port = port;
            if (port > 0) ++found;
        }
        if (MatchesKey(NFS_AT(rdata_008C8388, 0xc), text, frame.value, target)) {
            ::nfs::str::bytes::CopyPadded(target.tag, frame.value, 0x3f);
            reinterpret_cast<volatile char*>(target.tag)[0x3f] = 0;
            ++found;
        }
        if (MatchesKey(NFS_AT(rdata_008C8388), text, frame.value, target)) {
            const int count = Number(frame.value);
            if (count > 1 && count < 0x20) {
                target.sendCount = count;
                ++found;
            }
        }
        if (MatchesKey(NFS_AT(rdata_008C837C), text, frame.value, target)) {
            const int port = Number(frame.value);
            if (port > 0) target.sourcePort = port;
        }
    }
    const int answer = found == 4 ? 1 : 0;
    ::nfs::runtime::StackCookie::CheckNative(frame.cookie);
    return answer;
}
}  // namespace nfs::net
