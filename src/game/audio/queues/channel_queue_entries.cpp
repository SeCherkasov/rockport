#include "game/audio/queues/channel_queue.h"
#include "core/hook.h"

namespace nfs::audio {
// The exposed 16-byte frame stays 24 bytes below the original argument word.
__attribute__((naked, noipa)) int AudioChannelQueue::Drain(unsigned) {
    asm volatile("subl $20,%%esp\n\t.cfi_adjust_cfa_offset 20\n\t"
        "leal 24(%%esp),%%eax\n\tmovl %%esp,%%edx\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "addl $20,%%esp\n\t.cfi_adjust_cfa_offset -20\n\tret"
        : : [body] "i"(&DrainIncoming) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x008324dd, nfs::audio::AudioChannelQueue::Drain);
NFS_DIAGNOSTIC_CODE(0x008324dd, nfs::audio::AudioChannelQueue::Drain);
NFS_BIND_CODE(0x008325bf, nfs::audio::AudioChannelQueue::DrainDefault);
NFS_DIAGNOSTIC_CODE(0x008325bf, nfs::audio::AudioChannelQueue::DrainDefault);
