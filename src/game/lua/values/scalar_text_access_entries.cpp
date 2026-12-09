#include "game/lua/values/scalar_text_conversion.h"
#include "core/hook.h"

namespace nfs::lua {

const char* ScalarTextConversion::Text(ValueStack*, int) {
    // Index precedes the native saved-register homes; state follows them.
    // Reserve the native conversion packet while private stage helpers run.
    asm volatile("movl 8(%%esp),%%edx\n\t"
                 "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
                 "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-12\n\t"
                 "movl 12(%%esp),%%edi\n\t"
                 "subl $8,%%esp\n\t.cfi_adjust_cfa_offset 8\n\t"
                 "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "addl $16,%%esp\n\t.cfi_adjust_cfa_offset -16\n\t"
                 "movl %%eax,%%esi\n\ttestl %%esi,%%esi\n\tjz 2f\n\t"
                 "testl %%edx,%%edx\n\tjnz 1f\n\t"
                 // Native ConvertNumber packet: selected S-C, state S-10.
                 "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P1\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "testl %%eax,%%eax\n\tjz 2f\n\t"
                 "1: subl $8,%%esp\n\t.cfi_adjust_cfa_offset 8\n\t"
                 "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P2\n\t"
                 "addl $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tjmp 3f\n\t"
                 "2: xorl %%eax,%%eax\n\t"
                 "3: popl %%edi\n\t.cfi_restore 7\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&SelectTextIncoming), "i"(&ConvertNumber), "i"(&TextPayload)
                 : "memory");
}

}  // namespace nfs::lua

NFS_BIND_CODE(0x00614d10, nfs::lua::ScalarTextConversion::Text);
NFS_DIAGNOSTIC_CODE(0x00614d10, nfs::lua::ScalarTextConversion::Text);
NFS_BIND_CODE(0x00618920, nfs::lua::ScalarTextConversion::Text);
NFS_DIAGNOSTIC_CODE(0x00618920, nfs::lua::ScalarTextConversion::Text);
