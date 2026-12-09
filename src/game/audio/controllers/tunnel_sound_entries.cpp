#include "game/audio/controllers/tunnel_sound_controller.h"
#include "game/audio/controllers/sound_controller_delete_entry.h"
#include "core/hook.h"
#include "core/original.h"
namespace nfs::audio {
void* NFS_THISCALL SFXCTL_Tunnel_SFXCTL_Tunnel(void* self) {
    return static_cast<TunnelSoundController*>(self)->Construct();
}
void NFS_THISCALL Refresh_4b55c0(void* self) {
    static_cast<TunnelSoundController*>(self)->RefreshSource();
}
void* NFS_THISCALL SFXCTL_Tunnel_GetTunnelType(void* self, void* point, int kind) {
    return static_cast<TunnelSoundController*>(self)->FindTunnel(static_cast<const float*>(point), kind);
}
void NFS_THISCALL SFXCTL_Tunnel_UpdateMixerOutputs(void* self) {
    static_cast<TunnelSoundController*>(self)->PublishMixerOutputs();
}
void NFS_THISCALL Offsets_4b5750(void* self, int shift) {
    static_cast<TunnelSoundController*>(self)->SetReverbShift(shift);
}
void NFS_THISCALL SFXCTL_Tunnel_SetCurrentReverbType(void* self, unsigned type, int shift) {
    static_cast<TunnelSoundController*>(self)->RequestReverb(type, shift);
}
void NFS_THISCALL UpdateDriveBySnds_4be4a0(void* self, float step) {
    static_cast<TunnelSoundController*>(self)->UpdateDriveBy(step);
}
void NFS_THISCALL SFXCTL_Tunnel_UpdateOcclusion(void* self, float step) {
    static_cast<TunnelSoundController*>(self)->UpdateOcclusion(step);
}
void NFS_THISCALL UpdateReverb_4bea70(void* self, unsigned) {
    static_cast<TunnelSoundController*>(self)->UpdateReverb();
}
void NFS_THISCALL SFXCTL_Tunnel_UpdateReflectionParams(void* self, unsigned stepWord) {
    static_cast<TunnelSoundController*>(self)->UpdateReflection(stepWord);
}
void NFS_THISCALL SFXCTL_Tunnel_UpdateIsInTunnel(void* self, int) {
    static_cast<TunnelSoundController*>(self)->UpdateTunnelState();
}
void TunnelUpdateArgumentsEntry(TunnelSoundController* self,
                                const volatile unsigned* stepWord) {
    self->Update(*stepWord);
}
// These native entries borrow the original S4 cell through callbacks.
#define TUNNEL_ARGUMENT_FRONT(bridge) \
    asm volatile("lea 4(%%esp),%%eax\n\t" \
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t" \
                 "call %P0\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t" \
                 "ret $4\n\t" : : "i"(&bridge))
__attribute__((naked)) void NFS_THISCALL Update_4c8e00(void*, unsigned) {
    TUNNEL_ARGUMENT_FRONT(TunnelUpdateArgumentsEntry);
}
bool NFS_THISCALL TunnelHasOutputs(void* self) {
    return static_cast<TunnelSoundController*>(self)->base.output != nullptr;
}

void NFS_THISCALL TunnelSoundController::DestroyEntry(TunnelSoundController* self) {
    self->Destroy();
}
}  // namespace nfs::audio
#undef TUNNEL_ARGUMENT_FRONT
NFS_BIND_CODE(0x004b5440, nfs::audio::SFXCTL_Tunnel_SFXCTL_Tunnel);
NFS_DIAGNOSTIC_CODE(0x004b5440, nfs::audio::SFXCTL_Tunnel_SFXCTL_Tunnel);
NFS_BIND_CODE(0x004b55c0, nfs::audio::Refresh_4b55c0);
NFS_DIAGNOSTIC_CODE(0x004b55c0, nfs::audio::Refresh_4b55c0);
NFS_BIND_CODE(0x004b5620, nfs::audio::SFXCTL_Tunnel_GetTunnelType);
NFS_DIAGNOSTIC_CODE(0x004b5620, nfs::audio::SFXCTL_Tunnel_GetTunnelType);
NFS_BIND_CODE(0x004b5690, nfs::audio::SFXCTL_Tunnel_UpdateMixerOutputs);
NFS_DIAGNOSTIC_CODE(0x004b5690, nfs::audio::SFXCTL_Tunnel_UpdateMixerOutputs);
NFS_BIND_CODE(0x004b5750, nfs::audio::Offsets_4b5750);
NFS_DIAGNOSTIC_CODE(0x004b5750, nfs::audio::Offsets_4b5750);
NFS_BIND_CODE(0x004b57e0, nfs::audio::SFXCTL_Tunnel_SetCurrentReverbType);
NFS_DIAGNOSTIC_CODE(0x004b57e0, nfs::audio::SFXCTL_Tunnel_SetCurrentReverbType);
NFS_BIND_CODE(0x004be4a0, nfs::audio::UpdateDriveBySnds_4be4a0);
NFS_DIAGNOSTIC_CODE(0x004be4a0, nfs::audio::UpdateDriveBySnds_4be4a0);
NFS_BIND_CODE(0x004be8e0, nfs::audio::SFXCTL_Tunnel_UpdateOcclusion);
NFS_DIAGNOSTIC_CODE(0x004be8e0, nfs::audio::SFXCTL_Tunnel_UpdateOcclusion);
NFS_BIND_CODE(0x004bea70, nfs::audio::UpdateReverb_4bea70);
NFS_DIAGNOSTIC_CODE(0x004bea70, nfs::audio::UpdateReverb_4bea70);
NFS_BIND_CODE(0x004beb40, nfs::audio::SFXCTL_Tunnel_UpdateReflectionParams);
NFS_DIAGNOSTIC_CODE(0x004beb40, nfs::audio::SFXCTL_Tunnel_UpdateReflectionParams);
NFS_BIND_CODE(0x004c5c00, nfs::audio::SFXCTL_Tunnel_UpdateIsInTunnel);
NFS_DIAGNOSTIC_CODE(0x004c5c00, nfs::audio::SFXCTL_Tunnel_UpdateIsInTunnel);
NFS_BIND_CODE(0x004c8e00, nfs::audio::Update_4c8e00);
NFS_DIAGNOSTIC_CODE(0x004c8e00, nfs::audio::Update_4c8e00);
NFS_BIND_CODE(0x004b5410, nfs::audio::TunnelHasOutputs);
NFS_DIAGNOSTIC_CODE(0x004b5410, nfs::audio::TunnelHasOutputs);
NFS_BIND_CODE(0x004b55a0, nfs::audio::TunnelSoundController::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x004b55a0, nfs::audio::TunnelSoundController::DestroyEntry);
NFS_BIND_CODE(0x004b55b0, nfs::audio::SoundController::AttachSourceEntry);
NFS_DIAGNOSTIC_CODE(0x004b55b0, nfs::audio::SoundController::AttachSourceEntry);
NFS_BIND_CODE(0x004be470, nfs::audio::DeleteSoundControllerEntry<nfs::audio::TunnelSoundController>);
NFS_DIAGNOSTIC_CODE(0x004be470, nfs::audio::DeleteSoundControllerEntry<nfs::audio::TunnelSoundController>);
