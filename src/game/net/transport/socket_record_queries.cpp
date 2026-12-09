#include "game/net/transport/socketrecordprefix.h"
#include "game/runtime/security_cookie_storage.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
int NFS_STDCALL Select_8621a0(int count, void* reads, void* writes, void* errors, const void* timeout);
int NFS_STDCALL GetSockName_8621ac(unsigned socket, void* address, int* length);
int NFS_STDCALL GetPeerName_8621a6(unsigned socket, void* address, int* length);
int NFS_STDCALL WSAGetLastError_862116();

struct __attribute__((packed, may_alias)) SocketQueryArguments {
    SocketRecordPrefix* volatile record;
    volatile unsigned question;
    void* volatile answer;
    volatile int room;
};
// Native scratch begins at S+8: timeout, two fd_sets, peer, then saved cookie.
struct alignas(4) SocketQueryScratch {
    volatile unsigned timeout[2];
    volatile unsigned writable[65];
    volatile unsigned failed[65];
    unsigned char peer[16];
    volatile unsigned cookie;
};
static_assert(sizeof(SocketQueryScratch) == 0x224 &&
    offsetof(SocketQueryScratch, writable) == 8 &&
    offsetof(SocketQueryScratch, failed) == 0x10c &&
    offsetof(SocketQueryScratch, peer) == 0x210 &&
    offsetof(SocketQueryScratch, cookie) == 0x220);
namespace {
volatile signed char& ConnectionState(SocketRecordPrefix* record) {
    return *reinterpret_cast<volatile signed char*>(reinterpret_cast<uintptr_t>(record) + 0x14);
}
void ClearQueryAnswer(void* destination, unsigned count) {
    unsigned words = count >> 2;
    unsigned tail = count & 3u;
    asm volatile("rep stosl" : "+D"(destination), "+c"(words) : "a"(0) : "memory");
    asm volatile("rep stosb" : "+D"(destination), "+c"(tail) : "a"(0) : "memory");
}
}

int SocketRecordPrefix::Query(SocketRecordPrefix*, unsigned, void*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "lea 4(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&QueryBorrowed) : "eax", "ecx", "edx", "memory", "cc");
}

int SocketRecordPrefix::QueryBorrowed(SocketQueryArguments* arguments) {
    void* const answer = arguments->answer;
    SocketQueryScratch frame;
    frame.cookie = ::nfs::runtime::ReadSecurityCookie();
    if (answer != nullptr) ClearQueryAnswer(answer, static_cast<unsigned>(arguments->room));
    SocketRecordPrefix* const record = arguments->record;
    const unsigned socket = static_cast<volatile SocketRecordPrefix*>(record)->socket;
    int result;
    if (socket == 0xffffffffu) {
        result = -7;
    } else {
        const unsigned question = arguments->question;
        // Both address requests expose the caller's original S16 length cell.
        auto* const room = reinterpret_cast<volatile int*>(reinterpret_cast<uintptr_t>(arguments) + 12);
        if (question == 0x636f6e6eu || question == 0x70656572u) {
            GetPeerName_8621a6(socket, answer, const_cast<int*>(room));
            result = 0;
        } else if (question == 0x62696e64u) {
            GetSockName_8621ac(socket, answer, const_cast<int*>(room));
            result = 0;
        } else if (question == 0x73746174u) {
            result = PollConnectionState(record, socket, room, frame);
        } else {
            result = -1;
        }
    }
    ::nfs::runtime::StackCookie::CheckNative(frame.cookie);
    return result;
}

int SocketRecordPrefix::PollConnectionState(SocketRecordPrefix* record, unsigned socket,
                                           volatile int* room, SocketQueryScratch& frame) {
    if (ConnectionState(record) == 0) {
        frame.writable[1] = socket;
        frame.failed[1] = socket;
        frame.writable[0] = 1;
        frame.failed[0] = 1;
        frame.timeout[1] = 0;
        frame.timeout[0] = 0;
        const int reply = Select_8621a0(1, nullptr, const_cast<unsigned*>(frame.writable),
            const_cast<unsigned*>(frame.failed), const_cast<unsigned*>(frame.timeout));
        if (reply != 0) {
            if (frame.failed[0] != 0) ConnectionState(record) = -1;
            if (frame.writable[0] != 0) ConnectionState(record) = 1;
        }
    }
    if (ConnectionState(record) > 0) {
        const unsigned peerSocket = static_cast<volatile SocketRecordPrefix*>(record)->socket;
        *room = 16;
        const int reply = GetPeerName_8621a6(peerSocket, frame.peer, const_cast<int*>(room));
        // Native84B4C8 always asks for the error, including successful replies.
        const int error = WSAGetLastError_862116();
        if (reply < 0 && error == 0x2749) ConnectionState(record) = -1;
    }
    return ConnectionState(record) > 0 ? 1 : 0;
}
}  // namespace nfs::net
NFS_BIND_CODE(0x0084b350, nfs::net::SocketRecordPrefix::Query);
NFS_DIAGNOSTIC_CODE(0x0084b350, nfs::net::SocketRecordPrefix::Query);
