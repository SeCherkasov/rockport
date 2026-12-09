#include "game/audio/capture/wave_capture_device.h"
#include "core/hook.h"
namespace nfs::audio {
__attribute__((naked, noipa)) int WaveCaptureDevice::Open(void*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&OpenIncoming) : "memory");
}
__attribute__((naked, noipa)) unsigned WaveCaptureDevice::Close(void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&CloseIncoming) : "memory");
}
__attribute__((naked, noipa)) void WaveCaptureDevice::Enumerate(void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&EnumerateIncoming) : "memory");
}
__attribute__((naked, noipa)) void WaveCaptureDevice::Pump(void*, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&PumpIncoming) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x00865950, nfs::audio::WaveCaptureDevice::Open);
NFS_DIAGNOSTIC_CODE(0x00865950, nfs::audio::WaveCaptureDevice::Open);
NFS_BIND_CODE(0x00865a30, nfs::audio::WaveCaptureDevice::Close);
NFS_DIAGNOSTIC_CODE(0x00865a30, nfs::audio::WaveCaptureDevice::Close);
NFS_BIND_CODE(0x00865a80, nfs::audio::WaveCaptureDevice::Enumerate);
NFS_DIAGNOSTIC_CODE(0x00865a80, nfs::audio::WaveCaptureDevice::Enumerate);
NFS_BIND_CODE(0x00865eb0, nfs::audio::WaveCaptureDevice::Pump);
NFS_DIAGNOSTIC_CODE(0x00865eb0, nfs::audio::WaveCaptureDevice::Pump);
NFS_BIND_CODE(0x00866230, nfs::audio::WaveCaptureDevice::SetGain);
NFS_DIAGNOSTIC_CODE(0x00866230, nfs::audio::WaveCaptureDevice::SetGain);
