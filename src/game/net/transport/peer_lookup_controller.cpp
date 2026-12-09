#include "game/net/transport/socketrecordprefix.h"
#include "game/runtime/security_cookie_storage.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/net/transport/ipv4_socket_address.h"
#include "game/net/transport/peer_lookup_controller.h"
#include "game/net/transport/peer_lookup_replies.h"
#include "game/net/transport/peer_reply_status.h"
#include "game/net/transport/peer_lookup_state.h"
#include "game/net/transport/peer_address_request.h"
#include "game/net/http/http_fetch.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::net {

namespace {
struct __attribute__((may_alias)) RestartArguments {
    void* volatile lookup;
    volatile int port;
    const char* volatile name;
};
struct __attribute__((may_alias)) AttachArguments {
    void* volatile lookup;
    volatile unsigned socket;
    const void* volatile name;
};
struct AttachFrame {
    unsigned char answer[0x10];
    volatile unsigned cookie;
};
static_assert(offsetof(AttachFrame, cookie) == 0x10);
static_assert(sizeof(AttachFrame) == 0x14);

PeerLookupRecord& Hold(void* lookup) {
    asm volatile("" : "+r"(lookup) :: "memory");
    return *static_cast<PeerLookupRecord*>(lookup);
}
void CopySession(PeerLookupRecord& lookup, const void* name) {
    unsigned length = 0;
    if (name != nullptr) {
        auto* source = static_cast<const volatile unsigned char*>(name);
        auto* destination = reinterpret_cast<volatile unsigned char*>(lookup.session);
        for (; length != 0x3f; ++length) {
            const unsigned char byte = source[length];
            destination[length] = byte;
        }
    }
    reinterpret_cast<volatile unsigned char*>(lookup.session)[length] = 0;
}
void ClosePreviousTransfer(PeerLookupRecord& lookup) {
    if (void* socket = lookup.transfer.socket) {
        SocketRecordPrefix::ShutdownDirections(reinterpret_cast<SocketRecordPrefix*>(socket), 2);
        // Shutdown can replace the session; close the fresh field.
        SocketRecordPrefix::Close(reinterpret_cast<SocketRecordPrefix*>(lookup.transfer.socket));
    }
    lookup.transfer.socket = nullptr;
}
void ProcessReply(PeerLookupRecord& lookup, const char* response) {
    const char* const text = PeerReplyStatus::Read(response, &lookup.replyKind);
    const int kind = lookup.replyKind;
    if (kind == 0) {
        lookup.state = PeerLookupReplies::Parse(text, &lookup) != 0 ? 2 : 3;
    } else if (kind == 1) {
        if (PeerLookupReplies::ReportTargets(&lookup, text) >= 0) {
            PeerAddressRequest::Start(&lookup);
        } else {
            lookup.state = 3;
        }
    } else {
        lookup.state = 3;
    }
}
}  // namespace

int PeerLookupController::RestartIncoming(void* original) {
    auto& arguments = *static_cast<RestartArguments*>(original);
    const unsigned address = IPv4SocketAddress::LocalInterfaceHost();
    // Native864488/48C read these original cells after LocalAddress.
    auto& lookup = Hold(arguments.lookup);
    const char* const name = arguments.name;
    lookup.address = address;
    lookup.advertisedPort = arguments.port;
    CopySession(lookup, name);
    ClosePreviousTransfer(lookup);
    return PeerAddressRequest::Start(&lookup);
}
int PeerLookupController::AttachIncoming(void* original) {
    auto& arguments = *static_cast<AttachArguments*>(original);
    AttachFrame frame;
    frame.cookie = ::nfs::runtime::ReadSecurityCookie();
    void* const record = SocketRecordPrefix::AcquireExisting(arguments.socket);
    auto& lookup = Hold(arguments.lookup);
    lookup.boundSocket = record;
    int answer = 0;
    if (record != nullptr) {
        const unsigned address = IPv4SocketAddress::LocalInterfaceHost();
        void* const boundSocket = lookup.boundSocket;
        lookup.address = address;
        SocketRecordPrefix::Query(static_cast<SocketRecordPrefix*>(boundSocket), 0x62696e64u, frame.answer, 0x10);
        const unsigned port = (unsigned(frame.answer[2]) << 8) | frame.answer[3];
        const void* const name = arguments.name;
        lookup.advertisedPort = static_cast<int>(port);
        CopySession(lookup, name);
        ClosePreviousTransfer(lookup);
        answer = PeerAddressRequest::Start(&lookup);
    }
    const unsigned cookie = frame.cookie;
    ::nfs::runtime::StackCookie::CheckNative(cookie);
    return answer;
}
int PeerLookupController::Restart(void* lookup, int port, const char* name) {
    RestartArguments arguments{lookup, port, name};
    return RestartIncoming(&arguments);
}
int PeerLookupController::Attach(void* lookup, unsigned socket, const void* name) {
    AttachArguments arguments{lookup, socket, name};
    return AttachIncoming(&arguments);
}
void PeerLookupController::Advance(void* original) {
    auto& lookup = Hold(original);
    if (lookup.state == 1) {
        if (const char* response = HttpFetch::Pump(&lookup.transfer)) {
            ProcessReply(lookup, response);
        }
        if (lookup.transfer.status == 0x190 || lookup.transfer.state == 8) {
            lookup.state = 3;
        }
    }
    // This is a fresh state test, including mutations made by callbacks above.
    if (lookup.state == 4) {
        if (HttpFetch::Pump(&lookup.transfer) != nullptr) {
            lookup.state = lookup.transfer.status == 0xc8 ? 2 : 3;
        }
    }
}

int __attribute__((naked, noipa)) RestartPeerLookupEntry_864480() {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\taddl $4,%%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&PeerLookupController::RestartIncoming) : "memory");
}
int __attribute__((naked, noipa)) AttachPeerLookupEntry_864500() {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\taddl $4,%%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&PeerLookupController::AttachIncoming) : "memory");
}
}  // namespace nfs::net

NFS_BIND_CODE(0x00864480, nfs::net::RestartPeerLookupEntry_864480);
NFS_DIAGNOSTIC_CODE(0x00864480, nfs::net::RestartPeerLookupEntry_864480);
NFS_BIND_CODE(0x00864500, nfs::net::AttachPeerLookupEntry_864500);
NFS_DIAGNOSTIC_CODE(0x00864500, nfs::net::AttachPeerLookupEntry_864500);
NFS_BIND_CODE(0x008645d0, nfs::net::PeerLookupController::Advance);
NFS_DIAGNOSTIC_CODE(0x008645d0, nfs::net::PeerLookupController::Advance);
