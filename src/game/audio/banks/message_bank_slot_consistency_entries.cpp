#include "game/audio/banks/message_bank_slot_consistency.h"
#include "core/hook.h"
namespace nfs::audio {
__attribute__((naked, noipa)) unsigned* MessageBankSlotConsistency::ClearEntry() {
    asm volatile("pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&Clear) : "memory");
}
__attribute__((naked, noipa)) int MessageBankSlotConsistency::ReferencesResolvedEntry(void*) {
    asm volatile("leal 4(%%esp),%%edx\n\tpushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : [body] "i"(&ReferencesIncoming) : "memory");
}
__attribute__((naked, noipa)) unsigned MessageBankSlotConsistency::CheckEntry(MessageBankResolvedSlot*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : [body] "i"(&CheckIncoming) : "memory");
}
__attribute__((naked, noipa)) unsigned MessageBankSlotConsistency::Check(MessageBankResolvedSlot*, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tmovl 8(%%esp),%%edx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : [body] "i"(&CheckIncoming) : "memory");
}
}
NFS_BIND_CODE(0x00833706, nfs::audio::MessageBankSlotConsistency::ClearEntry);
NFS_DIAGNOSTIC_CODE(0x00833706, nfs::audio::MessageBankSlotConsistency::ClearEntry);
NFS_BIND_CODE(0x00833722, nfs::audio::MessageBankSlotConsistency::ReferencesResolvedEntry);
NFS_DIAGNOSTIC_CODE(0x00833722, nfs::audio::MessageBankSlotConsistency::ReferencesResolvedEntry);
NFS_BIND_CODE(0x00833784, nfs::audio::MessageBankSlotConsistency::CheckEntry);
NFS_DIAGNOSTIC_CODE(0x00833784, nfs::audio::MessageBankSlotConsistency::CheckEntry);
