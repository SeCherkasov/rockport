#include "game/audio/banks/message_bank_runtime.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
__attribute__((naked, noipa)) MessageBankRuntime::ReleaseHook*
MessageBankRuntime::Configure(AllocateHook*, ReleaseHook*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&ConfigureIncoming) : "memory");
}
// The native hook receives the original incoming stack word, without a copy.
// These tail fronts also retain the null/full-EAX reply and constant CFA4.
__attribute__((naked, noipa)) void* MessageBankRuntime::Allocate(unsigned) {
    asm volatile("movl %c[slot],%%ecx\n\txorl %%eax,%%eax\n\t"
        "testl %%ecx,%%ecx\n\tje 1f\n\tjmp *%%ecx\n1:\tret"
        : : [slot] "i"(NFS_AT_INT(bss_009C2BF8)) : "memory");
}
__attribute__((naked, noipa)) int MessageBankRuntime::Release(void*) {
    asm volatile("movl %c[slot],%%eax\n\ttestl %%eax,%%eax\n\t"
        "je 1f\n\tjmp *%%eax\n1:\tret"
        : : [slot] "i"(NFS_AT_INT(bss_009C2BFC)) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x008319cb, nfs::audio::MessageBankRuntime::Initialize);
NFS_DIAGNOSTIC_CODE(0x008319cb, nfs::audio::MessageBankRuntime::Initialize);
NFS_BIND_CODE(0x00832ec7, nfs::audio::MessageBankRuntime::Shutdown);
NFS_DIAGNOSTIC_CODE(0x00832ec7, nfs::audio::MessageBankRuntime::Shutdown);
NFS_BIND_CODE(0x00832d4b, nfs::audio::MessageBankRuntime::Configure);
NFS_DIAGNOSTIC_CODE(0x00832d4b, nfs::audio::MessageBankRuntime::Configure);
NFS_BIND_CODE(0x00832d5e, nfs::audio::MessageBankRuntime::Allocate);
NFS_DIAGNOSTIC_CODE(0x00832d5e, nfs::audio::MessageBankRuntime::Allocate);
NFS_BIND_CODE(0x00832d6d, nfs::audio::MessageBankRuntime::Release);
NFS_DIAGNOSTIC_CODE(0x00832d6d, nfs::audio::MessageBankRuntime::Release);
NFS_BIND_CODE(0x00832d79, nfs::audio::MessageBankRuntime::ResetSlots);
NFS_DIAGNOSTIC_CODE(0x00832d79, nfs::audio::MessageBankRuntime::ResetSlots);
