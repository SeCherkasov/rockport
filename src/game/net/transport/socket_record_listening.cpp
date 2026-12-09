#include "game/net/transport/socketrecordprefix.h"
#include "game/net/transport/socket_operation_result.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

namespace nfs::net {
int NFS_STDCALL Bind_862170(unsigned socket, const void* address, int length);
int NFS_STDCALL Listen_86217c(unsigned socket, int backlog);
int NFS_STDCALL WSAGetLastError_862116();
int NFS_STDCALL WSASetEvent_86216a(void* event);

namespace {
struct __attribute__((packed, may_alias)) EventCell {
    void* volatile event;
};
}

// 84AFB0 reads S12, S8 and S4 before the first callback and retains the
// record independently of its caller's physical S4 through event signalling.
int SocketRecordPrefix::BindLocal(SocketRecordPrefix*, const void*, int) {
    asm volatile("pushl 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[held]\n\taddl $12,%%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\tret"
        :: [held] "i" (&BindHeld)
        : "eax", "ecx", "edx", "memory", "cc");
}

int SocketRecordPrefix::BindHeld(
    SocketRecordPrefix* record, const void* address, int length) {
    const unsigned handle = static_cast<volatile SocketRecordPrefix*>(record)->socket;
    const int result = Bind_862170(handle, address, length);
    const int mapped = MapOperationReply(result);
    if (mapped == 0) SignalBoundSocket(record);
    return mapped;
}

// 84B080: cdecl2, with the complete mapped EAX reply and caller cleanup.
int SocketRecordPrefix::Listen(SocketRecordPrefix* record, int backlog) {
    const unsigned handle = static_cast<volatile SocketRecordPrefix*>(record)->socket;
    const int result = Listen_86217c(handle, backlog);
    return MapOperationReply(result);
}

int SocketRecordPrefix::MapOperationReply(int result) {
    // Winsock error sampling is unconditional, including successful calls.
    const int error = WSAGetLastError_862116();
    return SocketOperationResult::Map(result, error);
}

void SocketRecordPrefix::SignalBoundSocket(SocketRecordPrefix* record) {
    // Type is observed after mapping; the signal never replaces mapped EAX.
    const int type = static_cast<volatile SocketRecordPrefix*>(record)->type;
    if (type == 2 || type == 3) {
        const auto* const cell = reinterpret_cast<EventCell*>(NFS_AT(bss_009C3710));
        WSASetEvent_86216a(cell->event);
    }
}
}  // namespace nfs::net

NFS_BIND_CODE(0x0084afb0, nfs::net::SocketRecordPrefix::BindLocal);
NFS_DIAGNOSTIC_CODE(0x0084afb0, nfs::net::SocketRecordPrefix::BindLocal);
NFS_BIND_CODE(0x0084b080, nfs::net::SocketRecordPrefix::Listen);
NFS_DIAGNOSTIC_CODE(0x0084b080, nfs::net::SocketRecordPrefix::Listen);
