#include "game/audio/runtime/audio_runtime_session.h"
#include "core/hook.h"

namespace nfs::audio {
__attribute__((naked, noipa)) int AudioRuntimeSession::Start(int, int, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&StartIncoming) : "memory");
}
__attribute__((naked, noipa)) void AudioRuntimeSession::ForwardEntries(void*, void*, unsigned, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&ForwardIncoming) : "memory");
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00832e1f, nfs::audio::AudioRuntimeSession::Start);
NFS_DIAGNOSTIC_CODE(0x00832e1f, nfs::audio::AudioRuntimeSession::Start);
NFS_BIND_CODE(0x00829c50, nfs::audio::AudioRuntimeSession::OpenRegistry);
NFS_DIAGNOSTIC_CODE(0x00829c50, nfs::audio::AudioRuntimeSession::OpenRegistry);
NFS_BIND_CODE(0x00834af6, nfs::audio::AudioRuntimeSession::ForwardEntries);
NFS_DIAGNOSTIC_CODE(0x00834af6, nfs::audio::AudioRuntimeSession::ForwardEntries);
NFS_BIND_CODE(0x00829470, nfs::audio::AudioRuntimeSession::RegistryGate);
NFS_DIAGNOSTIC_CODE(0x00829470, nfs::audio::AudioRuntimeSession::RegistryGate);
