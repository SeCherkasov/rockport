#include "game/ai/pursuit/pursuit_jerk_tracking.h"
#include "game/ai/pursuit/aipursuit.h"
#include "core/hook.h"
namespace nfs::ai {
void PursuitJerkEntries::Run(AIPursuit* self, volatile float* elapsed) {
    self->UpdateJerkArgument(*elapsed);
}
__attribute__((naked, noipa))
void NFS_THISCALL UpdatePursuitJerk_419c30(AIPursuit*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
       "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
       "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
       : : [body] "i"(&PursuitJerkEntries::Run) : "memory");
}
// Native OnTask publishes its statistics byte after preparing this word.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void AIPursuit::UpdateJerkForTask(unsigned elapsedWord, unsigned char statistics) {
    AIPursuit* held = this;
    asm volatile("push %[elapsed]\n\tmovb %b[statistics],0xf0(%%esi)\n\t"
                 "mov %%esi,%%ecx\n\tcall %P[entry]"
       : "+S"(held)
       : [elapsed] "m"(elapsedWord), [statistics] "q"(statistics),
         [entry] "i"(&UpdatePursuitJerk_419c30)
       : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
         "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
}
NFS_BIND_CODE(0x00419c30, nfs::ai::UpdatePursuitJerk_419c30);
NFS_DIAGNOSTIC_CODE(0x00419c30, nfs::ai::UpdatePursuitJerk_419c30);
