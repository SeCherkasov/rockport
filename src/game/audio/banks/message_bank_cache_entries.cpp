#include "game/audio/banks/message_bank_cache.h"
#include "core/hook.h"
#include "core/preserve.h"

namespace nfs::audio {
__attribute__((naked, noipa)) int MessageBankCache::IsBelow(void*, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&IsBelowIncoming) : "memory");
}
__attribute__((naked, noipa)) int MessageBankCache::Find(const void*, void**) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&FindIncoming) : "memory");
}
// Exposed splitter words remain at native S−12 and S−8; ESI/EDI stay held.
NFS_TAKES_ESI_EDI_CDECL __attribute__((naked, noipa)) int MessageBankCache::NativeAdmit() {
    asm volatile("subl $12,%%esp\n\t.cfi_adjust_cfa_offset 12\n\t"
        "movl %%esp,%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "addl $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        : : [body] "i"(&AdmitWithFrame) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x00831cd3, nfs::audio::MessageBankCache::Find);
NFS_DIAGNOSTIC_CODE(0x00831cd3, nfs::audio::MessageBankCache::Find);
NFS_BIND_CODE(0x00832c64, nfs::audio::MessageBankCache::NativeAdmit);
NFS_DIAGNOSTIC_CODE(0x00832c64, nfs::audio::MessageBankCache::NativeAdmit);
NFS_BIND_CODE(0x00831df4, nfs::audio::MessageBankCache::Reset);
NFS_DIAGNOSTIC_CODE(0x00831df4, nfs::audio::MessageBankCache::Reset);

NFS_BIND_CODE(0x00831e32, nfs::audio::MessageBankCache::IsBelow);
NFS_DIAGNOSTIC_CODE(0x00831e32, nfs::audio::MessageBankCache::IsBelow);
