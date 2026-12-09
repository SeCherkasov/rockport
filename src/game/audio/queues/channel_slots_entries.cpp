#include "game/audio/queues/channel_slots.h"
#include "core/hook.h"

namespace nfs::audio {
// Below receives frame+4, exactly 40 bytes below the first incoming word.
__attribute__((naked, noipa)) int AudioChannelSlots::SelectBest(void*, unsigned) {
    asm volatile("subl $40,%%esp\n\t.cfi_adjust_cfa_offset 40\n\t"
        "leal 44(%%esp),%%eax\n\tmovl %%esp,%%edx\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "addl $40,%%esp\n\t.cfi_adjust_cfa_offset -40\n\tret"
        : : [body] "i"(&SelectIncoming) : "memory");
}
__attribute__((naked, noipa)) void AudioChannelSlots::ReleaseBefore(int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&ReleaseBeforeIncoming) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x00832336, nfs::audio::AudioChannelSlots::SelectBest);
NFS_DIAGNOSTIC_CODE(0x00832336, nfs::audio::AudioChannelSlots::SelectBest);
NFS_BIND_CODE(0x00834519, nfs::audio::AudioChannelSlots::PickEntry);
NFS_DIAGNOSTIC_CODE(0x00834519, nfs::audio::AudioChannelSlots::PickEntry);
NFS_BIND_CODE(0x00831f67, nfs::audio::AudioChannelSlots::Release);
NFS_DIAGNOSTIC_CODE(0x00831f67, nfs::audio::AudioChannelSlots::Release);
NFS_BIND_CODE(0x00831fc1, nfs::audio::AudioChannelSlots::ReleaseBefore);
NFS_DIAGNOSTIC_CODE(0x00831fc1, nfs::audio::AudioChannelSlots::ReleaseBefore);
