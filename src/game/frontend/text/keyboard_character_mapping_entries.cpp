#include "game/frontend/text/fekeyboard.h"
#include "core/hook.h"

namespace nfs::frontend {
// Each accepted predicate takes one physical word and consumes its low byte.
// Capture full physical EAX without narrowing through its bool declaration;
// original undocumented upper-bit equivalence/private provider homes remains qualified.
extern "C" unsigned NFS_STDCALL __attribute__((naked, noipa))
KeyboardCharacterPunctuationReply(unsigned) {
    asm volatile(
        "pushl %ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %ebp, -8\n\t"
        "movl %esp, %ebp\n\t.cfi_def_cfa_register %ebp\n\tandl $-16, %esp\n\t"
        "subl $12, %esp\n\tpushl 8(%ebp)\n\tcall " NFS_ASM_CODE(5677184) "\n\t"
        "leave\n\t.cfi_def_cfa %esp, 4\n\t.cfi_restore %ebp\n\tret $4\n\t");
}
extern "C" unsigned NFS_STDCALL __attribute__((naked, noipa))
KeyboardCharacterSubsetReply(unsigned) {
    asm volatile(
        "pushl %ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %ebp, -8\n\t"
        "movl %esp, %ebp\n\t.cfi_def_cfa_register %ebp\n\tandl $-16, %esp\n\t"
        "subl $12, %esp\n\tpushl 8(%ebp)\n\tcall " NFS_ASM_CODE(5677360) "\n\t"
        "leave\n\t.cfi_def_cfa %esp, 4\n\t.cfi_restore %ebp\n\tret $4\n\t");
}
extern "C" unsigned NFS_STDCALL __attribute__((naked, noipa))
KeyboardCharacterExtraPunctuationReply(unsigned) {
    asm volatile(
        "pushl %ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %ebp, -8\n\t"
        "movl %esp, %ebp\n\t.cfi_def_cfa_register %ebp\n\tandl $-16, %esp\n\t"
        "subl $12, %esp\n\tpushl 8(%ebp)\n\tcall " NFS_ASM_CODE(5677520) "\n\t"
        "leave\n\t.cfi_def_cfa %esp, 4\n\t.cfi_restore %ebp\n\tret $4\n\t");
}
extern "C" unsigned NFS_STDCALL __attribute__((naked, noipa))
KeyboardCharacterSeparatorReply(unsigned) {
    asm volatile(
        "pushl %ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %ebp, -8\n\t"
        "movl %esp, %ebp\n\t.cfi_def_cfa_register %ebp\n\tandl $-16, %esp\n\t"
        "subl $12, %esp\n\tpushl 8(%ebp)\n\tcall " NFS_ASM_CODE(5677616) "\n\t"
        "leave\n\t.cfi_def_cfa %esp, 4\n\t.cfi_restore %ebp\n\tret $4\n\t");
}
extern "C" unsigned __attribute__((noipa, force_align_arg_pointer))
KeyboardDecodeCharacterBody(FEKeyboard* self, unsigned slot, unsigned page, unsigned row,
    unsigned caps, const volatile unsigned char* savedShift, volatile unsigned* originalSlot,
    volatile unsigned* predicateArgument) {
    return self->DecodeKeyCharacterBorrowed(slot, page, row, caps, *savedShift,
                                            *originalSlot, *predicateArgument);
}

unsigned NFS_THISCALL __attribute__((naked, noipa))
FEKeyboard::ResolveKeyCharacter(FEKeyboard*, unsigned) {
    asm volatile(
        // Exact own prefix: S-4 receives ECX; its high byte at S-1 is overwritten
        // only after shift and caps have both been read. Remaining saves follow.
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl %%ecx, %%edx\n\tmovb 57(%%edx), %%al\n\ttestb %%al, %%al\n\t"
        "movb 58(%%edx), %%cl\n\tmovb %%al, 3(%%esp)\n\tjz 1f\n\t"
        "xorl %%eax, %%eax\n\ttestb %%cl, %%cl\n\tsete %%al\n\tjmp 2f\n\t"
        "1: xorl %%eax, %%eax\n\ttestb %%cl, %%cl\n\tsetne %%al\n\t2:\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebx, -12\n\t"
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebp, -16\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi, -20\n\t"
        "movl 44(%%edx), %%esi\n\tleal (%%eax,%%esi,2), %%eax\n\timull $45, %%eax\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%edi, -24\n\t"
        "movl 24(%%esp), %%edi\n\tmovzbl %%cl, %%ecx\n\t"
        // Reserve the real native predicate argument S-18; additional helper
        // arguments are private and do not replace original S4 or named homes.
        "subl $4, %%esp\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esp\n\t.cfi_adjust_cfa_offset 4\n\t"
        "leal 32(%%esp), %%ebx\n\tpushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "leal 31(%%esp), %%ebx\n\tpushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $32, %%esp\n\t.cfi_adjust_cfa_offset -32\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%edi\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\t"
        "popl %%ebp\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%ebp\n\t"
        "popl %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%ebx\n\t"
        "popl %%ecx\n\t.cfi_adjust_cfa_offset -4\n\tret $4\n\t"
        :: [body] "i"(&KeyboardDecodeCharacterBody) : "memory");
}
}  // namespace nfs::frontend
NFS_BIND_CODE(0x0056a050, nfs::frontend::FEKeyboard::FindKeySlot);
NFS_DIAGNOSTIC_CODE(0x0056a050, nfs::frontend::FEKeyboard::FindKeySlot);
NFS_BIND_CODE(0x0056a270, nfs::frontend::FEKeyboard::ResolveKeyCharacter);
NFS_DIAGNOSTIC_CODE(0x0056a270, nfs::frontend::FEKeyboard::ResolveKeyCharacter);
