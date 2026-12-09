#include "game/audio/vehicle/vehicle_sound_state.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::attrib {
void* NFS_THISCALL EAX_CarState_EAX_CarState(void* self, void* source, int kind, void* registryKey, void* context) {
    return static_cast<audio::VehicleSoundState*>(self)->Initialize(static_cast<Collection*>(source), kind, registryKey, context);
}
}  // namespace nfs::attrib

namespace nfs::audio {
void NFS_THISCALL DestroyCarState_4ca010(void* self) {
    static_cast<VehicleSoundState*>(self)->Destroy();
}
void* NFS_THISCALL BindRecordAt_4ab8f0(void* self, void* result, unsigned index) {
    return static_cast<VehicleSoundState*>(self)->BindWheelTerrain(static_cast<attrib::CollectionHandle*>(result), index);
}
int NFS_THISCALL EAX_CarState_GetWheelsOnGround(void* self) {
    return static_cast<VehicleSoundState*>(self)->WheelsOnGround();
}
void* NFS_THISCALL EAX_CarState_GetPrevWheelTerrain(void* self, void* result, unsigned index) {
    return static_cast<VehicleSoundState*>(self)->BindPreviousWheelTerrain(static_cast<attrib::CollectionHandle*>(result), index);
}
void* NFS_THISCALL Construct_4b8900(void* self) {
    return static_cast<WheelSoundRecord*>(self)->Initialize();
}
void NFS_THISCALL Sound_Wheel_Reset(void* self) {
    static_cast<WheelSoundRecord*>(self)->Reset();
}
void NFS_THISCALL Destroy_4aba50(void* self) {
    static_cast<WheelSoundRecord*>(self)->Destroy();
}
}  // namespace nfs::audio

namespace nfs::leaf18 {
void* EAX_CarState_Find(void* registryKey) {
    return audio::VehicleSoundState::Find(registryKey);
}
}  // namespace nfs::leaf18

NFS_BIND_CODE(0x004c9cb0, nfs::attrib::EAX_CarState_EAX_CarState);
NFS_DIAGNOSTIC_CODE(0x004c9cb0, nfs::attrib::EAX_CarState_EAX_CarState);
NFS_BIND_CODE(0x004ca010, nfs::audio::DestroyCarState_4ca010);
NFS_DIAGNOSTIC_CODE(0x004ca010, nfs::audio::DestroyCarState_4ca010);
NFS_BIND_CODE(0x004ab8f0, nfs::audio::BindRecordAt_4ab8f0);
NFS_DIAGNOSTIC_CODE(0x004ab8f0, nfs::audio::BindRecordAt_4ab8f0);
NFS_BIND_CODE(0x004abaa0, nfs::audio::EAX_CarState_GetWheelsOnGround);
NFS_DIAGNOSTIC_CODE(0x004abaa0, nfs::audio::EAX_CarState_GetWheelsOnGround);
NFS_BIND_CODE(0x004d26c0, nfs::audio::EAX_CarState_GetPrevWheelTerrain);
NFS_DIAGNOSTIC_CODE(0x004d26c0, nfs::audio::EAX_CarState_GetPrevWheelTerrain);
NFS_BIND_CODE(0x004b89d0, nfs::leaf18::EAX_CarState_Find);
NFS_DIAGNOSTIC_CODE(0x004b89d0, nfs::leaf18::EAX_CarState_Find);
NFS_BIND_CODE(0x004b8900, nfs::audio::Construct_4b8900);
NFS_DIAGNOSTIC_CODE(0x004b8900, nfs::audio::Construct_4b8900);
NFS_BIND_CODE(0x004ab150, nfs::audio::Sound_Wheel_Reset);
NFS_DIAGNOSTIC_CODE(0x004ab150, nfs::audio::Sound_Wheel_Reset);
NFS_BIND_CODE(0x004aba50, nfs::audio::Destroy_4aba50);
NFS_DIAGNOSTIC_CODE(0x004aba50, nfs::audio::Destroy_4aba50);
