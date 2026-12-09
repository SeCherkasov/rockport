#include "game/audio/banks/message_bank_condition_evaluation.h"
#include "core/hook.h"
namespace nfs::audio {
__attribute__((naked, noipa)) int MessageBankConditionEvaluation::EvaluateEntry(void*, const unsigned*, const unsigned char*) {
    asm volatile("leal 4(%%esp),%%edx\n\tpushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : [body] "i"(&EvaluateIncoming) : "memory");
}
__attribute__((naked, noipa)) int MessageBankConditionEvaluation::SlotsAllowedEntry(const unsigned char*, const unsigned*) {
    asm volatile("leal 4(%%esp),%%edx\n\tpushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : [body] "i"(&SlotsIncoming) : "memory");
}
__attribute__((naked, noipa)) int MessageBankConditionEvaluation::Evaluate(void*, void*, const unsigned*, const unsigned char*) {
    asm volatile("leal 8(%%esp),%%edx\n\tmovl 4(%%esp),%%eax\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : [body] "i"(&EvaluateIncoming) : "memory");
}
__attribute__((naked, noipa)) int MessageBankConditionEvaluation::SlotsAllowed(void*, const unsigned char*, const unsigned*) {
    asm volatile("leal 8(%%esp),%%edx\n\tmovl 4(%%esp),%%eax\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : [body] "i"(&SlotsIncoming) : "memory");
}
}
NFS_BIND_CODE(0x00833087, nfs::audio::MessageBankConditionEvaluation::EvaluateEntry);
NFS_DIAGNOSTIC_CODE(0x00833087, nfs::audio::MessageBankConditionEvaluation::EvaluateEntry);
NFS_BIND_CODE(0x0083331b, nfs::audio::MessageBankConditionEvaluation::SlotsAllowedEntry);
NFS_DIAGNOSTIC_CODE(0x0083331b, nfs::audio::MessageBankConditionEvaluation::SlotsAllowedEntry);
