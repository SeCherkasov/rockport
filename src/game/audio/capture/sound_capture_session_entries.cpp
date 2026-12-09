#include "game/audio/capture/sound_capture_session.h"
#include "core/hook.h"

namespace nfs::audio {
__attribute__((naked, noipa)) int SoundCaptureSession::Open(unsigned, int, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&OpenIncoming) : "memory");
}
__attribute__((naked, noipa)) int SoundCaptureSession::Read(void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&ReadIncoming) : "memory");
}
} // namespace nfs::audio

NFS_BIND_CODE(0x008201ff, nfs::audio::SoundCaptureSession::Open);
NFS_DIAGNOSTIC_CODE(0x008201ff, nfs::audio::SoundCaptureSession::Open);
NFS_BIND_CODE(0x00820310, nfs::audio::SoundCaptureSession::Read);
NFS_DIAGNOSTIC_CODE(0x00820310, nfs::audio::SoundCaptureSession::Read);
NFS_BIND_CODE(0x008203f6, nfs::audio::SoundCaptureSession::Close);
NFS_DIAGNOSTIC_CODE(0x008203f6, nfs::audio::SoundCaptureSession::Close);
