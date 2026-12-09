#include "game/lua/values/scalar_text_conversion.h"
#include "core/hook.h"

namespace nfs::lua {
int ScalarTextConversion::ParseNumber(const char*, float*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&ParseIncoming) : "memory");
}
int ScalarTextConversion::ConvertNumber(ValueStack*, Value*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&ConvertIncoming) : "memory");
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x00607570, nfs::lua::ScalarTextConversion::ParseNumber);
NFS_DIAGNOSTIC_CODE(0x00607570, nfs::lua::ScalarTextConversion::ParseNumber);
NFS_BIND_CODE(0x00614c50, nfs::lua::ScalarTextConversion::ConvertNumber);
NFS_DIAGNOSTIC_CODE(0x00614c50, nfs::lua::ScalarTextConversion::ConvertNumber);

NFS_BIND_CODE(0x00614d60, nfs::lua::ScalarTextConversion::TextLength);
NFS_DIAGNOSTIC_CODE(0x00614d60, nfs::lua::ScalarTextConversion::TextLength);
