#include "game/audio/banks/message_bank_row_state.h"
#include "core/hook.h"

namespace nfs::audio {
__attribute__((naked, noipa)) void MessageBankRowState::Push(void*, unsigned char) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&PushIncoming) : "memory");
}
__attribute__((naked, noipa)) unsigned MessageBankRowState::FindRecent(void*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&FindRecentIncoming) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x0083298b, nfs::audio::MessageBankRowState::Push);
NFS_DIAGNOSTIC_CODE(0x0083298b, nfs::audio::MessageBankRowState::Push);
NFS_BIND_CODE(0x008329be, nfs::audio::MessageBankRowState::FindRecent);
NFS_DIAGNOSTIC_CODE(0x008329be, nfs::audio::MessageBankRowState::FindRecent);
NFS_BIND_CODE(0x00832a00, nfs::audio::MessageBankRowState::ClearBitmap);
NFS_DIAGNOSTIC_CODE(0x00832a00, nfs::audio::MessageBankRowState::ClearBitmap);
NFS_BIND_CODE(0x00832a5c, nfs::audio::MessageBankRowState::MarkBitmapRange);
NFS_DIAGNOSTIC_CODE(0x00832a5c, nfs::audio::MessageBankRowState::MarkBitmapRange);
