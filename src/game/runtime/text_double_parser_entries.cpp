#include "game/runtime/text_double_parser.h"
#include "game/runtime/security_cookie_storage.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "core/hook.h"
#include "core/original.h"
namespace nfs::runtime {
__attribute__((naked, noipa)) double TextDoubleParser::Parse(const char*, const char**) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret\n\t"
        : : [body] "i"(&TextDoubleParser::ParseIncoming) : "memory");
}
// The scanner's twelve bytes end exactly at the native saved cookie.
__attribute__((naked, noipa)) ParsedDoubleRecord* TextDoubleParser::ScanRecord(
    ParsedDoubleRecord*, const char*) {
    asm volatile("pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tsubl $0x2c,%%esp\n\t"
        "movl " NFS_ASM_SECURITY_COOKIE_WORD ",%%eax\n\tmovl %%eax,-0x18(%%ebp)\n\t"
        "leal -0x24(%%ebp),%%eax\n\tpushl %%eax\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tcall %P[body]\n\t"
        "addl $8,%%esp\n\tmovl -0x18(%%ebp),%%ecx\n\t"
        "call " NFS_CHECK_NATIVE_STACK_COOKIE_SYMBOL "\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret\n\t"
        : : [body] "i"(&TextDoubleParser::ScanRecordIncoming) : "memory");
}
} // namespace nfs::runtime
NFS_BIND_CODE(0x007cabc0, nfs::runtime::TextDoubleParser::Parse);
NFS_DIAGNOSTIC_CODE(0x007cabc0, nfs::runtime::TextDoubleParser::Parse);
NFS_BIND_CODE(0x007dad40, nfs::runtime::TextDoubleParser::ScanRecord);
NFS_DIAGNOSTIC_CODE(0x007dad40, nfs::runtime::TextDoubleParser::ScanRecord);
