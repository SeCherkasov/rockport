#include "game/audio/banks/message_bank_registration.h"
#include "core/hook.h"

namespace nfs::audio {
__attribute__((naked, noipa)) int MessageBankRegistration::Claim(void*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&ClaimIncoming) : "memory");
}
__attribute__((naked, noipa)) int MessageBankRegistration::Release(void*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&ReleaseIncoming) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x00832ce2, nfs::audio::MessageBankRegistration::Claim);
NFS_DIAGNOSTIC_CODE(0x00832ce2, nfs::audio::MessageBankRegistration::Claim);
NFS_BIND_CODE(0x00832d08, nfs::audio::MessageBankRegistration::Release);
NFS_DIAGNOSTIC_CODE(0x00832d08, nfs::audio::MessageBankRegistration::Release);
NFS_BIND_CODE(0x00832d3d, nfs::audio::MessageBankRegistration::ClaimDefault);
NFS_DIAGNOSTIC_CODE(0x00832d3d, nfs::audio::MessageBankRegistration::ClaimDefault);
