#include "game/net/platform/socket_imports.h"
#include "game/runtime/security_cookie_storage.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/net/transport/socketrecordprefix.h"
#include "game/net/transport/session_lock.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
unsigned NFS_STDCALL Accept_862182(unsigned socket, void* address, int* length);
int NFS_STDCALL GetSockName_8621ac(unsigned socket, void* address, int* length);
int NFS_STDCALL GetPeerName_8621a6(unsigned socket, void* address, int* length);

struct __attribute__((packed, may_alias)) SocketAcceptArguments {
    SocketRecordPrefix* volatile listener;
    void* volatile address;
    int* volatile length;
};

namespace {
template<class T> volatile T& Cell(uintptr_t base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(base + offset);
}
struct __attribute__((packed, may_alias)) HeadCell { SocketRecordPrefix* volatile head; };
// Native S8..S14: option length and name length are distinct escaped cells.
struct alignas(4) AcquireScratch {
    volatile int name_length;
    unsigned char type_bits[4];
    volatile int option_length;
    volatile unsigned cookie;
};
static_assert(sizeof(AcquireScratch) == 16 &&
    offsetof(AcquireScratch, type_bits) == 4 &&
    offsetof(AcquireScratch, option_length) == 8 &&
    offsetof(AcquireScratch, cookie) == 12);
void ClearAddress(uintptr_t address) {
    if (address != 0) {
        Cell<unsigned>(address, 0) = 0;
        Cell<unsigned>(address, 4) = 0;
        Cell<unsigned>(address, 8) = 0;
        Cell<unsigned>(address, 12) = 0;
    }
}
}

// These local frames retain actual incoming cells, with caller cleanup.
SocketRecordPrefix* SocketRecordPrefix::Accept(SocketRecordPrefix*, void*, int*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "lea 4(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&AcceptBorrowed) : "eax", "ecx", "edx", "memory", "cc");
}
SocketRecordPrefix* SocketRecordPrefix::AcquireExisting(unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "lea 4(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&AcquireBorrowed) : "eax", "ecx", "edx", "memory", "cc");
}

SocketRecordPrefix* SocketRecordPrefix::AcceptBorrowed(SocketAcceptArguments* arguments) {
    auto* const listener = static_cast<volatile SocketRecordPrefix*>(arguments->listener);
    const unsigned handle = listener->socket;
    if (handle == 0xffffffffu) return nullptr;
    void* const address = arguments->address;
    int* const length = arguments->length;
    if (address != nullptr && static_cast<unsigned>(*reinterpret_cast<volatile int*>(length)) < 16u)
        return nullptr;
    if (listener->family != 2) return nullptr;
    const unsigned accepted = Accept_862182(handle, address, length);
    if (accepted == 0xffffffffu) return nullptr;
    const int protocol = listener->protocol;
    const int type = listener->type;
    const int family = listener->family;
    const SocketRecordCreationArguments creation{family, type, protocol};
    return Create(accepted, creation);
}

SocketRecordPrefix* SocketRecordPrefix::AcquireBorrowed(const volatile unsigned* socketCell) {
    AcquireScratch frame;
    frame.cookie = ::nfs::runtime::ReadSecurityCookie();
    SessionLock::Acquire(nullptr);
    SocketRecordPrefix* found = reinterpret_cast<HeadCell*>(NFS_AT(bss_009C36FC))->head;
    const unsigned socket = *socketCell;
    while (found != nullptr && reinterpret_cast<uintptr_t>(found) != socket)
        found = reinterpret_cast<SocketRecordPrefix*>(static_cast<volatile SocketRecordPrefix*>(found)->link);
    SessionLock::Release(nullptr);
    if (found == nullptr) {
        frame.option_length = 4;
        const int reply = GetSockOpt_8621ca(
            socket, 0, 0x1008, reinterpret_cast<char*>(frame.type_bits), const_cast<int*>(&frame.option_length));
        if (reply != -1) {
            // A native MOV transports the scratch bits even if the provider did not write.
            int type;
            asm volatile("movl %1,%0" : "=r"(type) : "m"(frame.type_bits) : "memory");
            const SocketRecordCreationArguments creation{2, type, 0};
            found = Create(socket, creation);
            const uintptr_t base = reinterpret_cast<uintptr_t>(found);
            const uintptr_t local = base + 0x1c;
            frame.name_length = 16;
            ClearAddress(local);
            const unsigned localSocket = Cell<unsigned>(base, 0x18);
            if (localSocket != 0xffffffffu)
                GetSockName_8621ac(localSocket, reinterpret_cast<void*>(local), const_cast<int*>(&frame.name_length));
            const uintptr_t peer = base + 0x2c;
            frame.name_length = 16;
            ClearAddress(peer);
            const unsigned peerSocket = Cell<unsigned>(base, 0x18);
            if (peerSocket != 0xffffffffu)
                GetPeerName_8621a6(peerSocket, reinterpret_cast<void*>(peer), const_cast<int*>(&frame.name_length));
            Cell<unsigned char>(base, 0x15) = 1;
        }
    }
    ::nfs::runtime::StackCookie::CheckNative(frame.cookie);
    return found;
}
}  // namespace nfs::net
NFS_BIND_CODE(0x0084b0b0, nfs::net::SocketRecordPrefix::Accept);
NFS_DIAGNOSTIC_CODE(0x0084b0b0, nfs::net::SocketRecordPrefix::Accept);
NFS_BIND_CODE(0x0084ba10, nfs::net::SocketRecordPrefix::AcquireExisting);
NFS_DIAGNOSTIC_CODE(0x0084ba10, nfs::net::SocketRecordPrefix::AcquireExisting);
