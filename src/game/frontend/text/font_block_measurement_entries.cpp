#if defined(__i386__)
#include "game/frontend/text/fengfont.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
namespace nfs::frontend {
struct FEngFontBlockEntries {
    static float __attribute__((noipa, force_align_arg_pointer)) Body(FEngFont* font,
        volatile unsigned* words, volatile FEngFont::BlockState* state, unsigned first) {
        return font->MeasureBlockArguments(words, state, first);
    }
};
float NFS_THISCALL FEngFont::MeasureBlock(FEngFont*, const unsigned short*, int,
                                       unsigned, unsigned, unsigned) {
    asm volatile(
        "movl 4(%%esp),%%eax\n\tsubl $0x14,%%esp\n\t.cfi_adjust_cfa_offset 20\n\t"
        "testl %%eax,%%eax\n\tpushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-28\n\t"
        "movl %%ecx,%%ebp\n\tjnz 1f\n\tflds %1\n\tjmp 4f\n\t"
        "1: pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-32\n\t"
        "movw (%%eax),%%bx\n\taddl $2,%%eax\n\t"
        "movl $0,0xc(%%esp)\n\tmovb $1,0xb(%%esp)\n\tmovb $0,0xa(%%esp)\n\t"
        "movl $0,0x10(%%esp)\n\tmovl $0,0x14(%%esp)\n\tmovl %%eax,0x20(%%esp)\n\t"
        "testw %%bx,%%bx\n\tjz 2f\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-36\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-40\n\t"
        "leal 0x10(%%esp),%%eax\n\tleal 0x28(%%esp),%%edx\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $16,%%esp\n\t.cfi_adjust_cfa_offset -16\n\t"
        "popl %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tjmp 3f\n\t"
        "2: flds 0xc(%%esp)\n\tfadds 0x24(%%ebp)\n\tfstps 0xc(%%esp)\n\tflds 0xc(%%esp)\n\t"
        "3: popl %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 3\n\t"
        "4: popl %%ebp\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 5\n\t"
        "addl $0x14,%%esp\n\t.cfi_adjust_cfa_offset -20\n\tret $0x14"
        : : "i"(&FEngFontBlockEntries::Body), "m"((*reinterpret_cast<const float*>(NFS_AT(sharedFloatZero)))) : "memory");
}
}  // namespace nfs::frontend
NFS_BIND_CODE(0x00591fd0, nfs::frontend::FEngFont::MeasureBlock);
NFS_DIAGNOSTIC_CODE(0x00591fd0, nfs::frontend::FEngFont::MeasureBlock);

#endif
