#include "game/audio/mixer/mixer_thread_service.h"
#include "core/hook.h"

namespace nfs::audio {
__attribute__((naked, noipa)) int MixerThreadService::StartDevice(int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&StartDeviceIncoming) : "memory");
}
__attribute__((naked, noipa)) int MixerThreadService::ResetDevice(int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&ResetDeviceIncoming) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x00820bc6, nfs::audio::MixerThreadService::LockedStep);
NFS_DIAGNOSTIC_CODE(0x00820bc6, nfs::audio::MixerThreadService::LockedStep);
NFS_BIND_CODE(0x00820bd7, nfs::audio::MixerThreadService::Run);
NFS_DIAGNOSTIC_CODE(0x00820bd7, nfs::audio::MixerThreadService::Run);
NFS_BIND_CODE(0x00820c64, nfs::audio::MixerThreadService::Launch);
NFS_DIAGNOSTIC_CODE(0x00820c64, nfs::audio::MixerThreadService::Launch);
NFS_BIND_CODE(0x00820c97, nfs::audio::MixerThreadService::StartDevice);
NFS_DIAGNOSTIC_CODE(0x00820c97, nfs::audio::MixerThreadService::StartDevice);
NFS_BIND_CODE(0x00820ccf, nfs::audio::MixerThreadService::ResetDevice);
NFS_DIAGNOSTIC_CODE(0x00820ccf, nfs::audio::MixerThreadService::ResetDevice);
