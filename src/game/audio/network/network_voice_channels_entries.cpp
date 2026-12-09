#include "game/audio/network/network_voice_engine.h"
#include "core/hook.h"

namespace nfs::audio {
// The original two words stay borrowed until each native field-before-formal read.
__attribute__((naked, noipa)) int NetworkVoiceEngine::ApplyVoiceMask(NetworkVoiceEngineState*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&ApplyVoiceMaskIncoming) : "memory");
}
__attribute__((naked, noipa)) unsigned NetworkVoiceEngine::ReadVoiceState(NetworkVoiceEngineState*, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&ReadVoiceStateIncoming) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x00865020, nfs::audio::NetworkVoiceEngine::ApplyVoiceMask);
NFS_DIAGNOSTIC_CODE(0x00865020, nfs::audio::NetworkVoiceEngine::ApplyVoiceMask);
NFS_BIND_CODE(0x00864bb0, nfs::audio::NetworkVoiceEngine::ReadVoiceState);
NFS_DIAGNOSTIC_CODE(0x00864bb0, nfs::audio::NetworkVoiceEngine::ReadVoiceState);
