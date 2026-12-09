#include "game/net/transport/socket_operation_result.h"
#include "game/net/platform/socket_imports.h"
#include "core/hook.h"

namespace nfs::net {

int SocketOperationResult::Map(int result, int error) {
    if (result >= 0) return result;
    if (error == 0x2733 || error == 0x2746 || error == 0x3e5) return 0;
    if (error == 0x2743 || error == 0x2751) return -5;
    if (error == 0x2749) return -2;
    if (error == 0x274d) return -6;
    return error == 0x2726 ? -11 : -7;
}

int SocketOperationResult::MapNative() {
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tlea 8(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tpop %%edx\n\t"
        ".cfi_adjust_cfa_offset -4\n\tpop %%ecx\n\t"
        ".cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&Map) : "eax", "memory", "cc");
}

int SocketOperationResult::MapLastError(int) {
    asm volatile("call %P[error]\n\tmov %%eax,%%ecx\n\t"
        "mov 4(%%esp),%%eax\n\tjmp %P[map]"
        :: [error] "i" (&WSAGetLastError_862116), [map] "i" (&MapNative)
        : "eax", "ecx", "edx", "memory", "cc");
}

} // namespace nfs::net

NFS_BIND_CODE(0x0084a840, nfs::net::SocketOperationResult::MapNative);
NFS_DIAGNOSTIC_CODE(0x0084a840, nfs::net::SocketOperationResult::MapNative);
NFS_BIND_CODE(0x0084a8b0, nfs::net::SocketOperationResult::MapLastError);
NFS_DIAGNOSTIC_CODE(0x0084a8b0, nfs::net::SocketOperationResult::MapLastError);
