#include "game/audio/queues/channel_messages.h"
#include "core/hook.h"

namespace nfs::audio {
__attribute__((naked, noipa)) int AudioChannelMessages::ClaimSlot(unsigned, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&ClaimIncoming) : "memory");
}
// Lookup/route expose both scratch cells at exactly input−16 and input−12.
__attribute__((naked, noipa)) int AudioChannelMessages::Deliver(void*) {
    asm volatile("subl $12,%%esp\n\t.cfi_adjust_cfa_offset 12\n\t"
        "leal 16(%%esp),%%eax\n\tmovl %%esp,%%edx\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "addl $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        : : [body] "i"(&DeliverIncoming) : "memory");
}
__attribute__((naked, noipa)) int AudioChannelMessages::Post(int, int, ...) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&PostIncoming) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x008320b7, nfs::audio::AudioChannelMessages::ClaimSlot);
NFS_DIAGNOSTIC_CODE(0x008320b7, nfs::audio::AudioChannelMessages::ClaimSlot);
NFS_BIND_CODE(0x0083215e, nfs::audio::AudioChannelMessages::Deliver);
NFS_DIAGNOSTIC_CODE(0x0083215e, nfs::audio::AudioChannelMessages::Deliver);
NFS_BIND_CODE(0x00832289, nfs::audio::AudioChannelMessages::Post);
NFS_DIAGNOSTIC_CODE(0x00832289, nfs::audio::AudioChannelMessages::Post);
