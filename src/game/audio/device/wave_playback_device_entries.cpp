#include "game/audio/device/wave_playback_device.h"
#include "core/hook.h"

namespace nfs::audio {
__attribute__((naked, noipa)) int WavePlaybackDevice::Open(void*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&OpenIncoming) : "memory");
}
__attribute__((naked, noipa)) unsigned WavePlaybackDevice::Close(void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&CloseIncoming) : "memory");
}
__attribute__((naked, noipa)) void WavePlaybackDevice::Enumerate(void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&EnumerateIncoming) : "memory");
}
__attribute__((naked, noipa)) void WavePlaybackDevice::PumpEntry() {
    asm volatile("pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&Pump) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x00865b00, nfs::audio::WavePlaybackDevice::Open);
NFS_DIAGNOSTIC_CODE(0x00865b00, nfs::audio::WavePlaybackDevice::Open);
NFS_BIND_CODE(0x00865bf0, nfs::audio::WavePlaybackDevice::Close);
NFS_DIAGNOSTIC_CODE(0x00865bf0, nfs::audio::WavePlaybackDevice::Close);
NFS_BIND_CODE(0x00865c40, nfs::audio::WavePlaybackDevice::Enumerate);
NFS_DIAGNOSTIC_CODE(0x00865c40, nfs::audio::WavePlaybackDevice::Enumerate);
NFS_BIND_CODE(0x00865d60, nfs::audio::WavePlaybackDevice::PumpEntry);
NFS_DIAGNOSTIC_CODE(0x00865d60, nfs::audio::WavePlaybackDevice::PumpEntry);
NFS_BIND_CODE(0x00866240, nfs::audio::WavePlaybackDevice::SetVolume);
NFS_DIAGNOSTIC_CODE(0x00866240, nfs::audio::WavePlaybackDevice::SetVolume);
