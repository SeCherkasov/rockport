#include "game/audio/network/network_voice_engine.h"
#include "core/hook.h"

namespace nfs::audio {
// Typed calls keep the actual third word available until after the send callback.
__attribute__((naked, noipa)) void NetworkVoiceEngine::ReleaseVoice(NetworkVoiceEngineState*, NetworkVoiceSlot*, int) {
    asm volatile("leal 12(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        : : [body] "i"(&ReleaseVoiceIncoming) : "memory");
}
// Original 8650D0 has engine in ESI, voice in EBX, and one borrowed stack word.
__attribute__((naked, noipa)) void NetworkVoiceEngine::ReleaseVoiceEntry(int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        : : [body] "i"(&ReleaseVoiceIncoming) : "memory");
}
__attribute__((naked, noipa)) void NetworkVoiceEngine::ReleaseVoicesLocked(NetworkVoiceEngineState*, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&ReleaseLockedIncoming) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x008650d0, nfs::audio::NetworkVoiceEngine::ReleaseVoiceEntry);
NFS_DIAGNOSTIC_CODE(0x008650d0, nfs::audio::NetworkVoiceEngine::ReleaseVoiceEntry);
NFS_BIND_CODE(0x00864b80, nfs::audio::NetworkVoiceEngine::ReleaseVoicesLocked);
NFS_DIAGNOSTIC_CODE(0x00864b80, nfs::audio::NetworkVoiceEngine::ReleaseVoicesLocked);
