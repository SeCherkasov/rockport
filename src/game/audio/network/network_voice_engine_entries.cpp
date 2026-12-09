#include "game/audio/network/network_voice_engine.h"
#include "core/hook.h"

namespace nfs::audio {
// Only original incoming-word identity requires these four tiny cdecl fronts.
__attribute__((naked, noipa)) NetworkVoiceEngineState* NetworkVoiceEngine::Create(int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&CreateIncoming) : "memory");
}
__attribute__((naked, noipa)) int NetworkVoiceEngine::AllocateVoices(NetworkVoiceEngineState*, const void*, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&AllocateIncoming) : "memory");
}
__attribute__((naked, noipa)) int NetworkVoiceEngine::StartLocked(NetworkVoiceEngineState*, int, const void*, unsigned, int, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&StartLockedIncoming) : "memory");
}
__attribute__((naked, noipa)) int NetworkVoiceEngine::Start(NetworkVoiceEngineState*, int, const void*, unsigned, int, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&StartIncoming) : "memory");
}
} // namespace nfs::audio

NFS_BIND_CODE(0x008648f0, nfs::audio::NetworkVoiceEngine::Run);
NFS_DIAGNOSTIC_CODE(0x008648f0, nfs::audio::NetworkVoiceEngine::Run);
NFS_BIND_CODE(0x00864960, nfs::audio::NetworkVoiceEngine::Create);
NFS_DIAGNOSTIC_CODE(0x00864960, nfs::audio::NetworkVoiceEngine::Create);
NFS_BIND_CODE(0x00864af0, nfs::audio::NetworkVoiceEngine::StartLocked);
NFS_DIAGNOSTIC_CODE(0x00864af0, nfs::audio::NetworkVoiceEngine::StartLocked);
NFS_BIND_CODE(0x00864c80, nfs::audio::NetworkVoiceEngine::SetProperty);
NFS_DIAGNOSTIC_CODE(0x00864c80, nfs::audio::NetworkVoiceEngine::SetProperty);
NFS_BIND_CODE(0x00864e80, nfs::audio::NetworkVoiceEngine::AllocateVoices);
NFS_DIAGNOSTIC_CODE(0x00864e80, nfs::audio::NetworkVoiceEngine::AllocateVoices);
NFS_BIND_CODE(0x008651e0, nfs::audio::NetworkVoiceEngine::FindSlot);
NFS_DIAGNOSTIC_CODE(0x008651e0, nfs::audio::NetworkVoiceEngine::FindSlot);
NFS_BIND_CODE(0x00865750, nfs::audio::NetworkVoiceEngine::Start);
NFS_DIAGNOSTIC_CODE(0x00865750, nfs::audio::NetworkVoiceEngine::Start);
