#include "game/audio/banks/message_bank_run_history.h"
#include "core/hook.h"
namespace nfs::audio {
__attribute__((naked, noipa)) int MessageBankRunHistory::Append(void*, unsigned) {
    asm volatile("leal 8(%%esp),%%eax\n\tmovl 4(%%esp),%%edx\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret" : : "i"(&AppendIncoming) : "memory");
}
__attribute__((naked, noipa)) int NFS_REGPARM3 MessageBankRunHistory::AppendEntry(int, void*, int, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret" : : "i"(&AppendIncoming) : "memory");
}
__attribute__((naked, noipa)) void MessageBankRunHistory::Shuffle(void*, void*) {
    asm volatile("leal 8(%%esp),%%edx\n\tmovl 4(%%esp),%%eax\n\tpushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret" : : "i"(&ShuffleIncoming) : "memory");
}
__attribute__((naked, noipa)) void NFS_REGPARM3 MessageBankRunHistory::ShuffleEntry(void*, int, int, void*) {
    asm volatile("leal 4(%%esp),%%edx\n\tpushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret" : : "i"(&ShuffleIncoming) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x008332f6, nfs::audio::MessageBankRunHistory::AppendEntry);
NFS_DIAGNOSTIC_CODE(0x008332f6, nfs::audio::MessageBankRunHistory::AppendEntry);
NFS_BIND_CODE(0x00833a21, nfs::audio::MessageBankRunHistory::ShuffleEntry);
NFS_DIAGNOSTIC_CODE(0x00833a21, nfs::audio::MessageBankRunHistory::ShuffleEntry);
