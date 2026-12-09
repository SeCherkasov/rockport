#include "game/audio/banks/message_bank_slot_resolution.h"
#include "core/hook.h"
namespace nfs::audio {
__attribute__((naked, noipa)) int MessageBankSlotResolution::ResolveEntry(void*) {
    asm volatile("leal 4(%%esp),%%edx\n\tpushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        : : [body] "i"(&ResolveIncoming) : "memory");
}
__attribute__((naked, noipa)) int MessageBankSlotResolution::Settle(void*, unsigned char*, void*, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&SettleIncoming) : "memory");
}
}
NFS_BIND_CODE(0x00833169, nfs::audio::MessageBankSlotResolution::ResolveEntry);
NFS_DIAGNOSTIC_CODE(0x00833169, nfs::audio::MessageBankSlotResolution::ResolveEntry);
NFS_BIND_CODE(0x008338c4, nfs::audio::MessageBankSlotResolution::Settle);
NFS_DIAGNOSTIC_CODE(0x008338c4, nfs::audio::MessageBankSlotResolution::Settle);
