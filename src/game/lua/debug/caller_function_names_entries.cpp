#include "game/lua/debug/caller_function_names.h"
#include "core/hook.h"

namespace nfs::lua {
// EAX is the current frame; the caller owns one original out-pointer word.
const char* __attribute__((naked, noipa)) CallerFunctionName_60b5b0(const char**) {
    asm volatile("leal 4(%%esp),%%edx\n\t"
                 "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $8,%%esp\n\t"
                 ".cfi_adjust_cfa_offset -8\n\tret"
                 :: "i"(&CallerFunctionNames::ResolveIncoming) : "memory");
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x0060b5b0, nfs::lua::CallerFunctionName_60b5b0);
NFS_DIAGNOSTIC_CODE(0x0060b5b0, nfs::lua::CallerFunctionName_60b5b0);
