#include "game/audio/voices/stream_voice_pool.h"
#include "core/hook.h"

namespace nfs::audio {
__attribute__((naked, noipa)) int StreamVoicePool::Start(int, int, int, int, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&StartIncoming) : "memory");
}
__attribute__((naked, noipa)) int StreamVoicePool::Close(int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&CloseIncoming) : "memory");
}
}  // namespace nfs::audio
NFS_BIND_CODE(0x0081c14f, nfs::audio::StreamVoicePool::Recycle);
NFS_DIAGNOSTIC_CODE(0x0081c14f, nfs::audio::StreamVoicePool::Recycle);
NFS_BIND_CODE(0x0081c3d6, nfs::audio::StreamVoicePool::Start);
NFS_DIAGNOSTIC_CODE(0x0081c3d6, nfs::audio::StreamVoicePool::Start);
NFS_BIND_CODE(0x0081c886, nfs::audio::StreamVoicePool::Close);
NFS_DIAGNOSTIC_CODE(0x0081c886, nfs::audio::StreamVoicePool::Close);
NFS_BIND_CODE(0x00821c48, nfs::audio::StreamVoicePool::Find);
NFS_DIAGNOSTIC_CODE(0x00821c48, nfs::audio::StreamVoicePool::Find);
