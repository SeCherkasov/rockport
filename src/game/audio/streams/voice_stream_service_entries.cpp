#include "game/audio/streams/voice_stream_service.h"
#include "core/hook.h"

namespace nfs::audio {
__attribute__((naked, noipa)) int VoiceStreamService::Open(
    const signed char*, int, int, void*, int, void*, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&OpenIncoming) : "memory");
}
}  // namespace nfs::audio
NFS_BIND_CODE(0x0081c930, nfs::audio::VoiceStreamService::Open);
NFS_DIAGNOSTIC_CODE(0x0081c930, nfs::audio::VoiceStreamService::Open);
NFS_BIND_CODE(0x0081c199, nfs::audio::VoiceStreamService::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x0081c199, nfs::audio::VoiceStreamService::ReleaseBlock);
NFS_BIND_CODE(0x0081c1b9, nfs::audio::VoiceStreamService::Consume);
NFS_DIAGNOSTIC_CODE(0x0081c1b9, nfs::audio::VoiceStreamService::Consume);
NFS_BIND_CODE(0x0081c771, nfs::audio::VoiceStreamService::Dispatch);
NFS_DIAGNOSTIC_CODE(0x0081c771, nfs::audio::VoiceStreamService::Dispatch);
NFS_BIND_CODE(0x0081c7b4, nfs::audio::VoiceStreamService::Pump);
NFS_DIAGNOSTIC_CODE(0x0081c7b4, nfs::audio::VoiceStreamService::Pump);
NFS_BIND_CODE(0x0081c90d, nfs::audio::VoiceStreamService::CloseAll);
NFS_DIAGNOSTIC_CODE(0x0081c90d, nfs::audio::VoiceStreamService::CloseAll);
