#include "game/audio/device/wave_voice_controller.h"
#include "core/hook.h"

namespace nfs::audio {
__attribute__((naked, noipa)) void* WaveVoiceController::Attach(int, void*, void*, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&AttachIncoming) : "memory");
}
__attribute__((naked, noipa)) void WaveVoiceController::Tick(void*, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&TickIncoming) : "memory");
}
__attribute__((naked, noipa)) int WaveVoiceController::SetProperty(void*, unsigned, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&SetPropertyIncoming) : "memory");
}
__attribute__((naked, noipa)) void WaveVoiceController::Receive(const char*, const void*, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&ReceiveIncoming) : "memory");
}
__attribute__((naked, noipa)) void WaveVoiceController::StartupEntry() {
    asm volatile("pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&Startup) : "memory");
}
__attribute__((naked, noipa)) void WaveVoiceController::ShutdownEntry() {
    asm volatile("pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&Shutdown) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x00866080, nfs::audio::WaveVoiceController::Attach);
NFS_DIAGNOSTIC_CODE(0x00866080, nfs::audio::WaveVoiceController::Attach);
NFS_BIND_CODE(0x00866160, nfs::audio::WaveVoiceController::Release);
NFS_DIAGNOSTIC_CODE(0x00866160, nfs::audio::WaveVoiceController::Release);
NFS_BIND_CODE(0x00865d00, nfs::audio::WaveVoiceController::StartupEntry);
NFS_DIAGNOSTIC_CODE(0x00865d00, nfs::audio::WaveVoiceController::StartupEntry);
NFS_BIND_CODE(0x00865cc0, nfs::audio::WaveVoiceController::ShutdownEntry);
NFS_DIAGNOSTIC_CODE(0x00865cc0, nfs::audio::WaveVoiceController::ShutdownEntry);
NFS_BIND_CODE(0x00866210, nfs::audio::WaveVoiceController::Tick);
NFS_DIAGNOSTIC_CODE(0x00866210, nfs::audio::WaveVoiceController::Tick);
NFS_BIND_CODE(0x00866260, nfs::audio::WaveVoiceController::SetProperty);
NFS_DIAGNOSTIC_CODE(0x00866260, nfs::audio::WaveVoiceController::SetProperty);
NFS_BIND_CODE(0x00866350, nfs::audio::WaveVoiceController::GetProperty);
NFS_DIAGNOSTIC_CODE(0x00866350, nfs::audio::WaveVoiceController::GetProperty);
NFS_BIND_CODE(0x008661c0, nfs::audio::WaveVoiceController::Receive);
NFS_DIAGNOSTIC_CODE(0x008661c0, nfs::audio::WaveVoiceController::Receive);
NFS_BIND_CODE(0x008661f0, nfs::audio::WaveVoiceController::Send);
NFS_DIAGNOSTIC_CODE(0x008661f0, nfs::audio::WaveVoiceController::Send);
