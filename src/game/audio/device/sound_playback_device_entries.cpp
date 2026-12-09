#include "game/audio/device/sound_playback_device.h"
#include "core/hook.h"

namespace nfs::audio {
__attribute__((naked, noipa)) int SoundPlaybackDevice::CreateBuffer(unsigned, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&CreateBufferIncoming) : "memory");
}
__attribute__((naked, noipa)) int SoundPlaybackDevice::Release(unsigned, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&ReleaseIncoming) : "memory");
}
__attribute__((naked, noipa)) int SoundPlaybackDevice::Shutdown(unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&ShutdownIncoming) : "memory");
}
__attribute__((naked, noipa)) int SoundPlaybackDevice::ProbeLayouts(unsigned char*, unsigned char*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&ProbeLayoutsIncoming) : "memory");
}
__attribute__((naked, noipa)) int SoundPlaybackDevice::Open(void*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&OpenIncoming) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x00820063, nfs::audio::SoundPlaybackDevice::WaitIdle);
NFS_DIAGNOSTIC_CODE(0x00820063, nfs::audio::SoundPlaybackDevice::WaitIdle);
NFS_BIND_CODE(0x0082007e, nfs::audio::SoundPlaybackDevice::CreateBuffer);
NFS_DIAGNOSTIC_CODE(0x0082007e, nfs::audio::SoundPlaybackDevice::CreateBuffer);
NFS_BIND_CODE(0x008201ae, nfs::audio::SoundPlaybackDevice::Release);
NFS_DIAGNOSTIC_CODE(0x008201ae, nfs::audio::SoundPlaybackDevice::Release);
NFS_BIND_CODE(0x00820416, nfs::audio::SoundPlaybackDevice::Shutdown);
NFS_DIAGNOSTIC_CODE(0x00820416, nfs::audio::SoundPlaybackDevice::Shutdown);
NFS_BIND_CODE(0x0082048d, nfs::audio::SoundPlaybackDevice::Window);
NFS_DIAGNOSTIC_CODE(0x0082048d, nfs::audio::SoundPlaybackDevice::Window);
NFS_BIND_CODE(0x008205c5, nfs::audio::SoundPlaybackDevice::ProbeLayouts);
NFS_DIAGNOSTIC_CODE(0x008205c5, nfs::audio::SoundPlaybackDevice::ProbeLayouts);
NFS_BIND_CODE(0x00820762, nfs::audio::SoundPlaybackDevice::Open);
NFS_DIAGNOSTIC_CODE(0x00820762, nfs::audio::SoundPlaybackDevice::Open);
NFS_BIND_CODE(0x00820907, nfs::audio::SoundPlaybackDevice::Service);
NFS_DIAGNOSTIC_CODE(0x00820907, nfs::audio::SoundPlaybackDevice::Service);
