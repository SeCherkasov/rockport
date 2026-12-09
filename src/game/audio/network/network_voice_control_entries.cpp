#include "game/audio/network/network_voice_engine.h"
#include "game/audio/device/wave_voice_controller.h"
#include "core/hook.h"

namespace nfs::audio {
// Query forwards the original three words after the native receiver/tag publications.
__attribute__((naked, noipa)) int NetworkVoiceEngine::GetProperty(NetworkVoiceEngineState*, unsigned, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "testl %%edx,%%edx\n\tjnz 1f\n\tret\n1:\tjmp %c[device]"
        : : [body] "i"(&QueryIncoming), [device] "i"(&WaveVoiceController::GetProperty) : "memory");
}
__attribute__((naked, noipa)) void NetworkVoiceEngine::ReleaseVoices(NetworkVoiceEngineState*, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&ReleaseIncoming) : "memory");
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00864c30, nfs::audio::NetworkVoiceEngine::GetProperty);
NFS_DIAGNOSTIC_CODE(0x00864c30, nfs::audio::NetworkVoiceEngine::GetProperty);
NFS_BIND_CODE(0x00865140, nfs::audio::NetworkVoiceEngine::ReleaseVoices);
NFS_DIAGNOSTIC_CODE(0x00865140, nfs::audio::NetworkVoiceEngine::ReleaseVoices);
