#include "game/audio/device/audio_decoder_registry.h"
#include "core/hook.h"

namespace nfs::audio {
__attribute__((naked, noipa)) void AudioDecoderRegistry::Register(
        unsigned, const AudioDecoderFunctions*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&RegisterIncoming) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x00866800, nfs::audio::AudioDecoderRegistry::Current);
NFS_DIAGNOSTIC_CODE(0x00866800, nfs::audio::AudioDecoderRegistry::Current);
NFS_BIND_CODE(0x00866820, nfs::audio::AudioDecoderRegistry::Register);
NFS_DIAGNOSTIC_CODE(0x00866820, nfs::audio::AudioDecoderRegistry::Register);
NFS_BIND_CODE(0x00866870, nfs::audio::AudioDecoderRegistry::Select);
NFS_DIAGNOSTIC_CODE(0x00866870, nfs::audio::AudioDecoderRegistry::Select);
NFS_BIND_CODE(0x008668e0, nfs::audio::AudioDecoderRegistry::Prepare);
NFS_DIAGNOSTIC_CODE(0x008668e0, nfs::audio::AudioDecoderRegistry::Prepare);
NFS_BIND_CODE(0x00866920, nfs::audio::AudioDecoderRegistry::Decode);
NFS_DIAGNOSTIC_CODE(0x00866920, nfs::audio::AudioDecoderRegistry::Decode);
NFS_BIND_CODE(0x00866960, nfs::audio::AudioDecoderRegistry::Flush);
NFS_DIAGNOSTIC_CODE(0x00866960, nfs::audio::AudioDecoderRegistry::Flush);
NFS_BIND_CODE(0x00866990, nfs::audio::AudioDecoderRegistry::Control);
NFS_DIAGNOSTIC_CODE(0x00866990, nfs::audio::AudioDecoderRegistry::Control);
NFS_BIND_CODE(0x00866f20, nfs::audio::AudioDecoderRegistry::Feed);
NFS_DIAGNOSTIC_CODE(0x00866f20, nfs::audio::AudioDecoderRegistry::Feed);
