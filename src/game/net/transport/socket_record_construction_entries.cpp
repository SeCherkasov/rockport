#include "game/net/transport/socketrecordprefix.h"
#include "core/hook.h"

namespace nfs::net {
struct SocketRecordConstructionEntry {
    __attribute__((noipa, force_align_arg_pointer))
    static void* Invoke(unsigned socket, const SocketRecordCreationArguments& arguments,
                        volatile unsigned& option) {
        return SocketRecordPrefix::CreateArguments(socket, arguments, option);
    }
};

// EAX socket, original S4/S8/S12 arguments, original S-4 option/reply cell.
__attribute__((naked)) void* MakeSocketRecord_84a8c0() {
    __asm__ volatile(
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "lea 8(%%esp), %%ecx\n\t"
        "mov %%esp, %%edx\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "lea 12(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "pop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t"
        "ret"
        : : "i"(&SocketRecordConstructionEntry::Invoke));
    __builtin_unreachable();
}
}

NFS_BIND_CODE(0x0084a8c0, nfs::net::MakeSocketRecord_84a8c0);
NFS_DIAGNOSTIC_CODE(0x0084a8c0, nfs::net::MakeSocketRecord_84a8c0);
