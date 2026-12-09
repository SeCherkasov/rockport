#include "game/frontend/settings/audio_settings_row.h"
#include "core/original.h"
#include "core/hook.h"

namespace nfs::frontend {
namespace {
unsigned PreserveReply(unsigned reply) {
    // Keep original action packets intact when crossing the native front.
    asm volatile("" : "+r"(reply) : : "memory");
    return reply;
}
}

struct AudioSettingsRowEntries {
    template<AudioVolumeChannel Channel>
    static unsigned NFS_THISCALL ApplyVolume(AudioSettingsRow* row,
                                             unsigned, unsigned key) {
        return PreserveReply(row->ApplyVolume(Channel, key));
    }

    template<AudioVolumeChannel Channel, unsigned Name>
    static unsigned NFS_THISCALL DrawVolume(AudioSettingsRow* row) {
        return row->DrawVolume(Channel, Name);
    }

    template<AudioBoolean Setting>
    static unsigned NFS_THISCALL Toggle(AudioSettingsRow* row,
                                        unsigned, unsigned key) {
        return PreserveReply(row->Toggle(Setting, key));
    }

    template<AudioBoolean Setting, unsigned Name>
    static unsigned NFS_THISCALL DrawBoolean(AudioSettingsRow* row) {
        return row->DrawBoolean(Setting, Name);
    }

    static unsigned NFS_THISCALL CycleOutputMode(AudioSettingsRow* row,
                                                unsigned, unsigned key) {
        return PreserveReply(row->CycleOutputMode(key));
    }

    static unsigned NFS_THISCALL DrawOutputMode(AudioSettingsRow* row) {
        return row->DrawOutputMode();
    }
};
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0050f160, nfs::frontend::AudioSettingsRowEntries::ApplyVolume<nfs::frontend::AudioVolumeChannel::Channel0>);
NFS_DIAGNOSTIC_CODE(0x0050f160, nfs::frontend::AudioSettingsRowEntries::ApplyVolume<nfs::frontend::AudioVolumeChannel::Channel0>);
NFS_BIND_CODE(0x0051af10, nfs::frontend::AudioSettingsRowEntries::DrawVolume<nfs::frontend::AudioVolumeChannel::Channel0, 0x26782c3eu>);
NFS_DIAGNOSTIC_CODE(0x0051af10, nfs::frontend::AudioSettingsRowEntries::DrawVolume<nfs::frontend::AudioVolumeChannel::Channel0, 0x26782c3eu>);
NFS_BIND_CODE(0x0050f1f0, nfs::frontend::AudioSettingsRowEntries::ApplyVolume<nfs::frontend::AudioVolumeChannel::Channel4>);
NFS_DIAGNOSTIC_CODE(0x0050f1f0, nfs::frontend::AudioSettingsRowEntries::ApplyVolume<nfs::frontend::AudioVolumeChannel::Channel4>);
NFS_BIND_CODE(0x0051af70, nfs::frontend::AudioSettingsRowEntries::DrawVolume<nfs::frontend::AudioVolumeChannel::Channel4, 0xfd487543u>);
NFS_DIAGNOSTIC_CODE(0x0051af70, nfs::frontend::AudioSettingsRowEntries::DrawVolume<nfs::frontend::AudioVolumeChannel::Channel4, 0xfd487543u>);
NFS_BIND_CODE(0x0050f320, nfs::frontend::AudioSettingsRowEntries::ApplyVolume<nfs::frontend::AudioVolumeChannel::Channel6>);
NFS_DIAGNOSTIC_CODE(0x0050f320, nfs::frontend::AudioSettingsRowEntries::ApplyVolume<nfs::frontend::AudioVolumeChannel::Channel6>);
NFS_BIND_CODE(0x0051b0f0, nfs::frontend::AudioSettingsRowEntries::DrawVolume<nfs::frontend::AudioVolumeChannel::Channel6, 0x218e4b08u>);
NFS_DIAGNOSTIC_CODE(0x0051b0f0, nfs::frontend::AudioSettingsRowEntries::DrawVolume<nfs::frontend::AudioVolumeChannel::Channel6, 0x218e4b08u>);
NFS_BIND_CODE(0x0050f3b0, nfs::frontend::AudioSettingsRowEntries::ApplyVolume<nfs::frontend::AudioVolumeChannel::Channel5>);
NFS_DIAGNOSTIC_CODE(0x0050f3b0, nfs::frontend::AudioSettingsRowEntries::ApplyVolume<nfs::frontend::AudioVolumeChannel::Channel5>);
NFS_BIND_CODE(0x0051b150, nfs::frontend::AudioSettingsRowEntries::DrawVolume<nfs::frontend::AudioVolumeChannel::Channel5, 0xa2b1f888u>);
NFS_DIAGNOSTIC_CODE(0x0051b150, nfs::frontend::AudioSettingsRowEntries::DrawVolume<nfs::frontend::AudioVolumeChannel::Channel5, 0xa2b1f888u>);
NFS_BIND_CODE(0x0050f440, nfs::frontend::AudioSettingsRowEntries::ApplyVolume<nfs::frontend::AudioVolumeChannel::Channel1>);
NFS_DIAGNOSTIC_CODE(0x0050f440, nfs::frontend::AudioSettingsRowEntries::ApplyVolume<nfs::frontend::AudioVolumeChannel::Channel1>);
NFS_BIND_CODE(0x0051b1b0, nfs::frontend::AudioSettingsRowEntries::DrawVolume<nfs::frontend::AudioVolumeChannel::Channel1, 0x9e5fb82au>);
NFS_DIAGNOSTIC_CODE(0x0051b1b0, nfs::frontend::AudioSettingsRowEntries::DrawVolume<nfs::frontend::AudioVolumeChannel::Channel1, 0x9e5fb82au>);
NFS_BIND_CODE(0x0050f4d0, nfs::frontend::AudioSettingsRowEntries::ApplyVolume<nfs::frontend::AudioVolumeChannel::FrontendMusic>);
NFS_DIAGNOSTIC_CODE(0x0050f4d0, nfs::frontend::AudioSettingsRowEntries::ApplyVolume<nfs::frontend::AudioVolumeChannel::FrontendMusic>);
NFS_BIND_CODE(0x0051b210, nfs::frontend::AudioSettingsRowEntries::DrawVolume<nfs::frontend::AudioVolumeChannel::FrontendMusic, 0x418e681du>);
NFS_DIAGNOSTIC_CODE(0x0051b210, nfs::frontend::AudioSettingsRowEntries::DrawVolume<nfs::frontend::AudioVolumeChannel::FrontendMusic, 0x418e681du>);
NFS_BIND_CODE(0x0050f570, nfs::frontend::AudioSettingsRowEntries::ApplyVolume<nfs::frontend::AudioVolumeChannel::Channel3>);
NFS_DIAGNOSTIC_CODE(0x0050f570, nfs::frontend::AudioSettingsRowEntries::ApplyVolume<nfs::frontend::AudioVolumeChannel::Channel3>);
NFS_BIND_CODE(0x0051b270, nfs::frontend::AudioSettingsRowEntries::DrawVolume<nfs::frontend::AudioVolumeChannel::Channel3, 0xdf21eac2u>);
NFS_DIAGNOSTIC_CODE(0x0051b270, nfs::frontend::AudioSettingsRowEntries::DrawVolume<nfs::frontend::AudioVolumeChannel::Channel3, 0xdf21eac2u>);
NFS_BIND_CODE(0x0050f280, nfs::frontend::AudioSettingsRowEntries::Toggle<nfs::frontend::AudioBoolean::UnknownToggle>);
NFS_DIAGNOSTIC_CODE(0x0050f280, nfs::frontend::AudioSettingsRowEntries::Toggle<nfs::frontend::AudioBoolean::UnknownToggle>);
NFS_BIND_CODE(0x0050f2d0, nfs::frontend::AudioSettingsRowEntries::Toggle<nfs::frontend::AudioBoolean::EaTraxMusicMode>);
NFS_DIAGNOSTIC_CODE(0x0050f2d0, nfs::frontend::AudioSettingsRowEntries::Toggle<nfs::frontend::AudioBoolean::EaTraxMusicMode>);
NFS_BIND_CODE(0x0051afd0, nfs::frontend::AudioSettingsRowEntries::DrawBoolean<nfs::frontend::AudioBoolean::UnknownToggle, 0xa3dbb390u>);
NFS_DIAGNOSTIC_CODE(0x0051afd0, nfs::frontend::AudioSettingsRowEntries::DrawBoolean<nfs::frontend::AudioBoolean::UnknownToggle, 0xa3dbb390u>);
NFS_BIND_CODE(0x0051b060, nfs::frontend::AudioSettingsRowEntries::DrawBoolean<nfs::frontend::AudioBoolean::EaTraxMusicMode, 0xdcfb6b36u>);
NFS_DIAGNOSTIC_CODE(0x0051b060, nfs::frontend::AudioSettingsRowEntries::DrawBoolean<nfs::frontend::AudioBoolean::EaTraxMusicMode, 0xdcfb6b36u>);
NFS_BIND_CODE(0x0050f600, nfs::frontend::AudioSettingsRowEntries::CycleOutputMode);
NFS_DIAGNOSTIC_CODE(0x0050f600, nfs::frontend::AudioSettingsRowEntries::CycleOutputMode);
NFS_BIND_CODE(0x0051b2d0, nfs::frontend::AudioSettingsRowEntries::DrawOutputMode);
NFS_DIAGNOSTIC_CODE(0x0051b2d0, nfs::frontend::AudioSettingsRowEntries::DrawOutputMode);
