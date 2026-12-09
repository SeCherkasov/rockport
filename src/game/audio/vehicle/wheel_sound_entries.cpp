#include "game/audio/vehicle/wheel_sound_controller.h"
#include "core/original.h"
#include "core/hook.h"

namespace nfs::audio {
void* NFS_THISCALL SFXCTL_Wheel_SFXCTL_Wheel(void* self) {
    return static_cast<WheelSoundController*>(self)->Construct();
}
void NFS_THISCALL Destroy_4b3390(void* self) {
    static_cast<WheelSoundController*>(self)->Destroy();
}
void* NFS_THISCALL SFXCTL_Wheel_GetWheelPos(void* self, int first, int second) {
    return static_cast<WheelSoundController*>(self)->GetWheelPosition(first, second);
}
}
namespace nfs::attrib {
void NFS_THISCALL SFXCTL_Wheel_InitSFX(void* self) {
    static_cast<audio::WheelSoundController*>(self)->InitializeEffects();
}
void NFS_THISCALL SFXCTL_Wheel_UpdateTireParams(void* self) {
    static_cast<audio::WheelSoundController*>(self)->UpdateTireParameters();
}
void NFS_THISCALL RebindRecordCollections_4bb6b0(void* self) {
    static_cast<audio::WheelSoundController*>(self)->UpdateSurfaceCollections();
}
}
namespace nfs::math {
void NFS_THISCALL SeedLeadAndTrailPoints(void* self) {
    static_cast<audio::WheelSoundController*>(self)->UpdateEmitterPositions();
}
}
NFS_BIND_CODE(0x004bb2e0, nfs::audio::SFXCTL_Wheel_SFXCTL_Wheel);
NFS_DIAGNOSTIC_CODE(0x004bb2e0, nfs::audio::SFXCTL_Wheel_SFXCTL_Wheel);
NFS_BIND_CODE(0x004b3390, nfs::audio::Destroy_4b3390);
NFS_DIAGNOSTIC_CODE(0x004b3390, nfs::audio::Destroy_4b3390);
NFS_BIND_CODE(0x004b3420, nfs::audio::SFXCTL_Wheel_GetWheelPos);
NFS_DIAGNOSTIC_CODE(0x004b3420, nfs::audio::SFXCTL_Wheel_GetWheelPos);
NFS_BIND_CODE(0x004bb480, nfs::attrib::SFXCTL_Wheel_InitSFX);
NFS_DIAGNOSTIC_CODE(0x004bb480, nfs::attrib::SFXCTL_Wheel_InitSFX);
NFS_BIND_CODE(0x004c4b90, nfs::attrib::SFXCTL_Wheel_UpdateTireParams);
NFS_DIAGNOSTIC_CODE(0x004c4b90, nfs::attrib::SFXCTL_Wheel_UpdateTireParams);
NFS_BIND_CODE(0x004bb6b0, nfs::attrib::RebindRecordCollections_4bb6b0);
NFS_DIAGNOSTIC_CODE(0x004bb6b0, nfs::attrib::RebindRecordCollections_4bb6b0);
NFS_BIND_CODE(0x004bb580, nfs::math::SeedLeadAndTrailPoints);
NFS_DIAGNOSTIC_CODE(0x004bb580, nfs::math::SeedLeadAndTrailPoints);
