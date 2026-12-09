#include "game/frontend/screens/menuzonetrigger.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend {
extern "C" const char* __attribute__((noipa, force_align_arg_pointer))
MenuZonePrepareList(MenuZoneTrigger* self, const char* screen) {
    return MenuZoneTrigger::PrepareChildList(self, screen);
}
extern "C" MenuZoneTrigger* __attribute__((noipa, force_align_arg_pointer))
MenuZoneConstructBody(MenuZoneTrigger* self, const char* screen,
    volatile unsigned* incoming, volatile unsigned* stage, volatile unsigned* savedSelf) {
    return self->InitializeBorrowed(screen, incoming, stage, savedSelf);
}
// Named data homes keep their original offsets and timing. The two reserved
// SEH metadata cells are private: portable runtime cleanup replaces the native
// handler/FS chain. Private helper cells and caller-saved residue are not an
// assertion of native stack/fault/return-address identity.
MenuZoneTrigger* NFS_THISCALL __attribute__((naked, noipa))
MenuZoneTrigger::Construct(MenuZoneTrigger*, void*, const char*, void*) {
    asm volatile(
        "pushl $-1\n\t.cfi_adjust_cfa_offset 4\n\t"
        "subl $8, %%esp\n\t.cfi_adjust_cfa_offset 8\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl 24(%%esp), %%eax\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebx, -24\n\t"
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebp, -28\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi, -32\n\t"
        "movl %%ecx, %%esi\n\t"
        // Leave future native EDI S-20 untouched until the list stores finish.
        "subl $4, %%esp\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[prepare]\n\t"
        "addl $12, %%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%edi, -36\n\t"
        "movl %%esi, 16(%%esp)\n\t"
        "leal 16(%%esp), %%ebx\n\tleal 28(%%esp), %%ecx\n\tleal 36(%%esp), %%edx\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "addl $20, %%esp\n\t.cfi_adjust_cfa_offset -20\n\t"
        "popl %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%edi\n\t"
        "movl %%esi, %%eax\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\t"
        "popl %%ebp\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%ebp\n\t"
        "popl %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%ebx\n\t"
        "addl $16, %%esp\n\t.cfi_adjust_cfa_offset -16\n\tret $12\n\t"
        :: [prepare] "i"(&MenuZonePrepareList), [body] "i"(&MenuZoneConstructBody)
        : "memory");
}
}  // namespace nfs::frontend
NFS_BIND_CODE(0x005a0530, nfs::frontend::MenuZoneTrigger::Construct);
NFS_DIAGNOSTIC_CODE(0x005a0530, nfs::frontend::MenuZoneTrigger::Construct);
