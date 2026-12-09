#if defined(__i386__)
#include "game/audio/mixing/voice_mix_ring.h"
#include "core/hook.h"
namespace nfs::audio {
__attribute__((naked, noipa)) VoiceMixRingState* VoiceMixRing::Create(int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&CreateIncoming) : "memory");
}
__attribute__((naked, noipa)) int VoiceMixRing::Drain(VoiceMixRingState*, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&DrainIncoming) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x00866e70, nfs::audio::VoiceMixRing::Create);
NFS_DIAGNOSTIC_CODE(0x00866e70, nfs::audio::VoiceMixRing::Create);
NFS_BIND_CODE(0x00866f00, nfs::audio::VoiceMixRing::Release);
NFS_DIAGNOSTIC_CODE(0x00866f00, nfs::audio::VoiceMixRing::Release);
NFS_BIND_CODE(0x00866f80, nfs::audio::VoiceMixRing::Drain);
NFS_DIAGNOSTIC_CODE(0x00866f80, nfs::audio::VoiceMixRing::Drain);

#else
#include "game/audio/mixing/voice_mix_ring.h"
#include <cstdint>
namespace nfs::audio {
VoiceMixRingState* VoiceMixRing::Create(int count) {
    const volatile ArgumentWord input = static_cast<unsigned>(count);
    return CreateIncoming(&input);
}
int VoiceMixRing::Drain(VoiceMixRingState* ring, void* output) {
    return DrainNative(ring, output);
}
}
#endif
