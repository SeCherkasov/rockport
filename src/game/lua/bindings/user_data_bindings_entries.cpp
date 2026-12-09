#include "game/lua/bindings/user_data_bindings.h"
#include "core/hook.h"

namespace nfs::lua {
void* UserDataBindings::MatchType(ValueStack*, int, const char*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[run]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [run] "i"(&MatchTypeIncoming) : "eax", "ecx", "edx", "memory", "cc");
}
// 61ADF0 receives state in ESI, name in EAX, and borrows two stack words.
unsigned __attribute__((naked, noipa)) BindUserDataGlobal(void*, const char*) {
    asm volatile("leal 4(%%esp),%%edx\n\tpushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[run]\n\taddl $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        :: [run] "i"(&UserDataBindings::PublishGlobal) : "eax", "ecx", "edx", "memory", "cc");
}
}
NFS_BIND_CODE(0x00614f10, nfs::lua::UserDataBindings::AllocateAndPush);
NFS_DIAGNOSTIC_CODE(0x00614f10, nfs::lua::UserDataBindings::AllocateAndPush);
NFS_BIND_CODE(0x00615aa0, nfs::lua::UserDataBindings::MatchType);
NFS_DIAGNOSTIC_CODE(0x00615aa0, nfs::lua::UserDataBindings::MatchType);
NFS_BIND_CODE(0x0060d7b0, nfs::lua::UserDataBindings::ResolveKey);
NFS_DIAGNOSTIC_CODE(0x0060d7b0, nfs::lua::UserDataBindings::ResolveKey);
NFS_BIND_CODE(0x0061adf0, nfs::lua::BindUserDataGlobal);
NFS_DIAGNOSTIC_CODE(0x0061adf0, nfs::lua::BindUserDataGlobal);
