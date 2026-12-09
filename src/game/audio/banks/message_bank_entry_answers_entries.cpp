#include "game/audio/banks/message_bank_entry_answers.h"
#include "core/hook.h"
namespace nfs::audio {
// Borrow all four actual cdecl words, including the record/scratch home.
__attribute__((naked, noipa)) int MessageBankEntryAnswers::Collect(void*, void*, const int*, int*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&CollectIncoming) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x00834b82, nfs::audio::MessageBankEntryAnswers::Collect);
NFS_DIAGNOSTIC_CODE(0x00834b82, nfs::audio::MessageBankEntryAnswers::Collect);
