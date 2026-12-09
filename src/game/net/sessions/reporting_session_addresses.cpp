#include "game/net/sessions/reporting_session.h"
#include "game/net/transport/ipv4_socket_address.h"
#include "game/net/transport/session_discovery.h"
#include "game/string/byte_string.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "core/hook.h"
#include <bit>

namespace nfs::net {
namespace {
struct AdvertisementFrame {
    char address[0x20];
    char name[0x20];
    char second[0x20];
    char block[0x200];
    volatile unsigned cookie;
};
static_assert(offsetof(AdvertisementFrame, block) == 0x60);
static_assert(offsetof(AdvertisementFrame, cookie) == 0x260);

bool SameName(const char* left, const char* right) {
    for (;;) {
        if (left[0] != right[0]) return false;
        if (left[0] == 0) return true;
        if (left[1] != right[1]) return false;
        if (left[1] == 0) return true;
        left += 2;
        right += 2;
    }
}

char* CopyAdvertisementField(char* text, char* end, char* field, unsigned capacity) {
    *end = 0;
    str::bytes::CopyPaddedTerminated(field, text, capacity);
    return end + 1;
}

char* TakeAdvertisementField(char* text, int delimiter, char* field, unsigned capacity) {
    return CopyAdvertisementField(text, str::bytes::Find(text, delimiter), field, capacity);
}

char* SplitAdvertisementFieldIncoming(const volatile unsigned* actual, char* text,
                                      unsigned delimiter)
    __attribute__((noipa, force_align_arg_pointer));
char* SplitAdvertisementFieldIncoming(const volatile unsigned* actual, char* text,
                                      unsigned delimiter) {
    char* const end = str::bytes::Find(text, static_cast<signed char>(delimiter));
    const unsigned capacity = actual[1];
    auto* const field = reinterpret_cast<char*>(actual[0]);
    return CopyAdvertisementField(text, end, field, capacity);
}
}

// Native input is AL/EDI plus the destination and capacity on the caller stack.
char* __attribute__((naked, noipa)) SplitAdvertisementFieldEntry(char*, unsigned) {
    asm volatile(
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "lea 12(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        : : [body] "i"(&SplitAdvertisementFieldIncoming) : "memory");
}

int ReportingSession::RefreshIncoming(const volatile unsigned* input) {
    AdvertisementFrame frame;
    frame.cookie = runtime::StackCookie::Capture();
    auto* current = reinterpret_cast<ReportingSession*>(input[0]);
    const int lines = SessionDiscovery::ReadAdvertisements(
        static_cast<SessionDiscoveryPrefix*>(current->transport), current->requestName,
        frame.block, sizeof frame.block);
    int reply = lines;
    if (lines > 0) {
        char* walk = frame.block;
        int remaining = lines;
        do {
            char* cut = TakeAdvertisementField(walk, '\t', frame.name, sizeof frame.name);
            cut = TakeAdvertisementField(cut, '\t', frame.second, sizeof frame.second);
            // The native record skips four extra bytes after the second tab.
            walk = TakeAdvertisementField(cut + 4, '\n', frame.address, sizeof frame.address);
            char* const port = str::bytes::Find(frame.address, ':');
            *port = 0;
            const unsigned value = IPv4SocketAddress::ParseWord(frame.address);
            int count = static_cast<volatile ReportingSession*>(current)->peerCount;
            unsigned index = 0;
            if (count > 0) {
                auto* peer = current->Peer(0);
                do {
                    auto* const addressWord = static_cast<volatile unsigned*>(&peer->identity.second);
                    if (SameName(peer->identity.name, frame.name) && *addressWord != value)
                        *addressWord = value;
                    // 85BF40 reloads actual S4 even on the final iteration.
                    current = reinterpret_cast<ReportingSession*>(input[0]);
                    count = static_cast<volatile ReportingSession*>(current)->peerCount;
                    ++index;
                    peer = reinterpret_cast<ReportingSessionPeer*>(
                        reinterpret_cast<unsigned char*>(peer) + 0xb0);
                    if (static_cast<int>(index) >= count) break;
                } while (true);
            }
            reply = std::bit_cast<int>(index);
        } while (--remaining != 0);
    }
    return std::bit_cast<int>(runtime::StackCookie::PreserveReply(
        frame.cookie, std::bit_cast<unsigned>(reply)));
}

int ReportingSession::RefreshAddresses(ReportingSession*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&RefreshIncoming) : "memory");
}
} // namespace nfs::net
NFS_BIND_CODE(0x0085be30, nfs::net::ReportingSession::RefreshAddresses);
NFS_DIAGNOSTIC_CODE(0x0085be30, nfs::net::ReportingSession::RefreshAddresses);
NFS_BIND_CODE(0x0085be00, nfs::net::SplitAdvertisementFieldEntry);
NFS_DIAGNOSTIC_CODE(0x0085be00, nfs::net::SplitAdvertisementFieldEntry);
