#include "game/audio/vehicle/hybrid_motor_controller.h"
#include "core/hook.h"
#include "core/original.h"
namespace nfs::audio {
void NFS_THISCALL Destroy_4b4b00(void* self) {
    static_cast<::nfs::audio::HybridMotorController*>(self)->Destroy();
}
}
NFS_BIND_CODE(0x4b4b00, nfs::audio::Destroy_4b4b00);
NFS_DIAGNOSTIC_CODE(0x4b4b00, nfs::audio::Destroy_4b4b00);
namespace nfs::audio {
void NFS_THISCALL SetRange_4b4b60(void* self, unsigned value) {
    static_cast<::nfs::audio::HybridMotorController*>(self)->SetRange(value);
}
}
NFS_BIND_CODE(0x4b4b60, nfs::audio::SetRange_4b4b60);
NFS_DIAGNOSTIC_CODE(0x4b4b60, nfs::audio::SetRange_4b4b60);
namespace nfs::sweep24 {
void NFS_THISCALL SFXCTL_HybridMotor_AttachController(void* self, void* record) {
    static_cast<::nfs::audio::HybridMotorController*>(self)->AttachController(record);
}
}
NFS_BIND_CODE(0x4b4c60, nfs::sweep24::SFXCTL_HybridMotor_AttachController);
NFS_DIAGNOSTIC_CODE(0x4b4c60, nfs::sweep24::SFXCTL_HybridMotor_AttachController);
namespace nfs::audio {
void NFS_THISCALL SFXCTL_HybridMotor_UpdateVolumeRedlining(void* self) {
    static_cast<::nfs::audio::HybridMotorController*>(self)->UpdateVolumeRedlining();
}
}
NFS_BIND_CODE(0x4b4dd0, nfs::audio::SFXCTL_HybridMotor_UpdateVolumeRedlining);
NFS_DIAGNOSTIC_CODE(0x4b4dd0, nfs::audio::SFXCTL_HybridMotor_UpdateVolumeRedlining);
namespace nfs::audio {
void NFS_THISCALL HybridUpdateParams_4c5900(void* self, unsigned step) {
    static_cast<::nfs::audio::HybridMotorController*>(self)->UpdateParameters();
}
}
NFS_BIND_CODE(0x4c5900, nfs::audio::HybridUpdateParams_4c5900);
NFS_DIAGNOSTIC_CODE(0x4c5900, nfs::audio::HybridUpdateParams_4c5900);
namespace nfs::audio {
void NFS_THISCALL SFXCTL_HybridMotor_UpdateSingleMixEng(void* self, int) {
    static_cast<::nfs::audio::HybridMotorController*>(self)->UpdateSingleMix();
}
}
NFS_BIND_CODE(0x4bd160, nfs::audio::SFXCTL_HybridMotor_UpdateSingleMixEng);
NFS_DIAGNOSTIC_CODE(0x4bd160, nfs::audio::SFXCTL_HybridMotor_UpdateSingleMixEng);
namespace nfs::audio {
void NFS_THISCALL SFXCTL_HybridMotor_UpdateDualMixEng(void* self, int) {
    static_cast<::nfs::audio::HybridMotorController*>(self)->UpdateDualMix();
}
}
NFS_BIND_CODE(0x4bd650, nfs::audio::SFXCTL_HybridMotor_UpdateDualMixEng);
NFS_DIAGNOSTIC_CODE(0x4bd650, nfs::audio::SFXCTL_HybridMotor_UpdateDualMixEng);
namespace nfs::audio {
void NFS_THISCALL SFXCTL_HybridMotor_UpdateMixerOutputs(void* self) {
    static_cast<::nfs::audio::HybridMotorController*>(self)->UpdateMixerOutputs();
}
}
NFS_BIND_CODE(0x4bdc30, nfs::audio::SFXCTL_HybridMotor_UpdateMixerOutputs);
NFS_DIAGNOSTIC_CODE(0x4bdc30, nfs::audio::SFXCTL_HybridMotor_UpdateMixerOutputs);
namespace nfs::audio {
int NFS_THISCALL FeedSampleRing_4b4ca0(void* self) {
    return static_cast<::nfs::audio::HybridMotorController*>(self)->FeedSamples();
}
}
NFS_BIND_CODE(0x4b4ca0, nfs::audio::FeedSampleRing_4b4ca0);
NFS_DIAGNOSTIC_CODE(0x4b4ca0, nfs::audio::FeedSampleRing_4b4ca0);

namespace nfs::audio {
void* NFS_THISCALL Construct_4b4a20(void* self) {
    return static_cast<HybridMotorController*>(self)->Construct();
}
}
NFS_BIND_CODE(0x004b4a20, nfs::audio::Construct_4b4a20);
NFS_DIAGNOSTIC_CODE(0x004b4a20, nfs::audio::Construct_4b4a20);
