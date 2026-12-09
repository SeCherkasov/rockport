#include "game/audio/mixer/mixer_lifecycle.h"
#include "core/hook.h"

namespace nfs::audio {
#define NFS_MIXER_ARGUMENT(target) \
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret" \
        : : [body] "i"(&target) : "memory")
__attribute__((naked, noipa)) void MixerLifecycle::Prepare(const void*) { NFS_MIXER_ARGUMENT(PrepareIncoming); }
__attribute__((naked, noipa)) void MixerLifecycle::SetChannelGain(float) { NFS_MIXER_ARGUMENT(SetChannelGainIncoming); }
#undef NFS_MIXER_ARGUMENT
}  // namespace nfs::audio
NFS_BIND_CODE(0x00822ef7, nfs::audio::MixerLifecycle::Prepare);
NFS_DIAGNOSTIC_CODE(0x00822ef7, nfs::audio::MixerLifecycle::Prepare);
NFS_BIND_CODE(0x008228db, nfs::audio::MixerLifecycle::SetChannelGain);
NFS_DIAGNOSTIC_CODE(0x008228db, nfs::audio::MixerLifecycle::SetChannelGain);
NFS_BIND_CODE(0x00822b40, nfs::audio::MixerLifecycle::Release);
NFS_DIAGNOSTIC_CODE(0x00822b40, nfs::audio::MixerLifecycle::Release);
NFS_BIND_CODE(0x00822bec, nfs::audio::MixerLifecycle::SelectDispatch);
NFS_DIAGNOSTIC_CODE(0x00822bec, nfs::audio::MixerLifecycle::SelectDispatch);
