#include "game/audio/vehicle/road_noise_sound.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::audio {
void NFS_THISCALL InitSFX_4dab10(void* self) {
    static_cast<::nfs::audio::RoadNoiseSound*>(self)->InitializeEffects();
}
void NFS_THISCALL ProcessUpdate_4f3600(void* self) {
    static_cast<::nfs::audio::RoadNoiseSound*>(self)->Update();
}
void NFS_THISCALL CARSFX_RoadNoise_Destroy(void* self) {
    static_cast<::nfs::audio::RoadNoiseSound*>(self)->ReleaseChannels();
}
void NFS_THISCALL CARSFX_RoadNoise_Play(void* self, int mode, int side) {
    static_cast<::nfs::audio::RoadNoiseSound*>(self)->PlaySurface(mode, side);
}
void NFS_THISCALL CARSFX_RoadNoise_PlayTransition(void* self, int mode, int side) {
    static_cast<::nfs::audio::RoadNoiseSound*>(self)->PlayTransition(mode, side);
}
void NFS_THISCALL CARSFX_RoadNoise_GenerateRoadNoise(void* self) {
    static_cast<::nfs::audio::RoadNoiseSound*>(self)->GenerateParameters();
}
void* NFS_THISCALL MakeStreamReader(void* self) {
    return static_cast<::nfs::audio::RoadNoiseSound*>(self)->Initialize();
}
void NFS_THISCALL DestroyRoadNoise_4f5830(void* self) {
    static_cast<::nfs::audio::RoadNoiseSound*>(self)->Destroy();
}
void* NFS_THISCALL Delete_4f7bd0(void* self, unsigned flags) {
    return static_cast<::nfs::audio::RoadNoiseSound*>(self)->Delete(flags);
}
}  // namespace nfs::audio

namespace nfs::sweep24 {
void NFS_THISCALL CARSFX_RoadNoise_AttachController(void* self, void* controller) {
    static_cast<::nfs::audio::RoadNoiseSound*>(self)->AttachController(controller);
}
int NFS_THISCALL TranslateCode_4dacf0(void* self, unsigned mode) {
    return static_cast<::nfs::audio::RoadNoiseSound*>(self)->LevelIndex(mode);
}
}  // namespace nfs::sweep24

NFS_BIND_CODE(0x004dab10, nfs::audio::InitSFX_4dab10);
NFS_DIAGNOSTIC_CODE(0x004dab10, nfs::audio::InitSFX_4dab10);
NFS_BIND_CODE(0x004f3600, nfs::audio::ProcessUpdate_4f3600);
NFS_DIAGNOSTIC_CODE(0x004f3600, nfs::audio::ProcessUpdate_4f3600);
NFS_BIND_CODE(0x004e6790, nfs::audio::CARSFX_RoadNoise_Destroy);
NFS_DIAGNOSTIC_CODE(0x004e6790, nfs::audio::CARSFX_RoadNoise_Destroy);
NFS_BIND_CODE(0x004db000, nfs::audio::CARSFX_RoadNoise_Play);
NFS_DIAGNOSTIC_CODE(0x004db000, nfs::audio::CARSFX_RoadNoise_Play);
NFS_BIND_CODE(0x004ed4c0, nfs::audio::CARSFX_RoadNoise_PlayTransition);
NFS_DIAGNOSTIC_CODE(0x004ed4c0, nfs::audio::CARSFX_RoadNoise_PlayTransition);
NFS_BIND_CODE(0x004dad70, nfs::audio::CARSFX_RoadNoise_GenerateRoadNoise);
NFS_DIAGNOSTIC_CODE(0x004dad70, nfs::audio::CARSFX_RoadNoise_GenerateRoadNoise);
NFS_BIND_CODE(0x004f57d0, nfs::audio::MakeStreamReader);
NFS_DIAGNOSTIC_CODE(0x004f57d0, nfs::audio::MakeStreamReader);
NFS_BIND_CODE(0x004f5830, nfs::audio::DestroyRoadNoise_4f5830);
NFS_DIAGNOSTIC_CODE(0x004f5830, nfs::audio::DestroyRoadNoise_4f5830);
NFS_BIND_CODE(0x004f7bd0, nfs::audio::Delete_4f7bd0);
NFS_DIAGNOSTIC_CODE(0x004f7bd0, nfs::audio::Delete_4f7bd0);
NFS_BIND_CODE(0x004daa90, nfs::sweep24::CARSFX_RoadNoise_AttachController);
NFS_DIAGNOSTIC_CODE(0x004daa90, nfs::sweep24::CARSFX_RoadNoise_AttachController);
NFS_BIND_CODE(0x004dacf0, nfs::sweep24::TranslateCode_4dacf0);
NFS_DIAGNOSTIC_CODE(0x004dacf0, nfs::sweep24::TranslateCode_4dacf0);
