#include "game/audio/network/network_voice_engine.h"
#include "core/hook.h"

namespace nfs::audio {
// The original engine word is not read until the singleton guard passes.
__attribute__((naked, noipa)) void NetworkVoiceEngine::Stop(NetworkVoiceEngineState*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&StopIncoming) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x00864a60, nfs::audio::NetworkVoiceEngine::Stop);
NFS_DIAGNOSTIC_CODE(0x00864a60, nfs::audio::NetworkVoiceEngine::Stop);
NFS_BIND_CODE(0x00864f10, nfs::audio::NetworkVoiceEngine::ClearStorage);
NFS_DIAGNOSTIC_CODE(0x00864f10, nfs::audio::NetworkVoiceEngine::ClearStorage);
