#include "game/audio/effects/common_sound.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::audio {
void* NFS_THISCALL Construct_4c37e0(void* self) {
    return static_cast<CommonSound*>(self)->Initialize();
}

void NFS_THISCALL Destruct_4af880(void* self) {
    static_cast<CommonSound*>(self)->Destroy();
}

void* NFS_THISCALL Delete_4b97e0(void* self, unsigned flags) {
    return static_cast<CommonSound*>(self)->Delete(flags);
}

void NFS_THISCALL Store28_4af8a0(void* self, unsigned source, unsigned kind) {
    static_cast<CommonSound*>(self)->AttachSource(reinterpret_cast<void*>(source), kind);
}

void NFS_THISCALL Update_4af940(void* self, unsigned /*unused*/) {
    static_cast<CommonSound*>(self)->Update();
}

void NFS_THISCALL EAXCommon_MsgPlayMiscSound(void* self, void* message) {
    static_cast<CommonSound*>(self)->HandleMiscSound(message);
}

int NFS_THISCALL Play_4b9900(void* self, int number) {
    return static_cast<CommonSound*>(self)->Play(number);
}

int NFS_THISCALL Fire_4b9ab0(void* self, void* parameters) {
    return static_cast<CommonSound*>(self)->PlayParameters(parameters);
}
}  // namespace nfs::audio


namespace nfs::audio {
int NFS_THISCALL CommonStatus_4af9b0(void* self, unsigned token) {
    return CommonSound::Status(token);
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004c37e0, nfs::audio::Construct_4c37e0);
NFS_DIAGNOSTIC_CODE(0x004c37e0, nfs::audio::Construct_4c37e0);
NFS_BIND_CODE(0x004af880, nfs::audio::Destruct_4af880);
NFS_DIAGNOSTIC_CODE(0x004af880, nfs::audio::Destruct_4af880);
NFS_BIND_CODE(0x004b97e0, nfs::audio::Delete_4b97e0);
NFS_DIAGNOSTIC_CODE(0x004b97e0, nfs::audio::Delete_4b97e0);
NFS_BIND_CODE(0x004af8a0, nfs::audio::Store28_4af8a0);
NFS_DIAGNOSTIC_CODE(0x004af8a0, nfs::audio::Store28_4af8a0);
NFS_BIND_CODE(0x004af940, nfs::audio::Update_4af940);
NFS_DIAGNOSTIC_CODE(0x004af940, nfs::audio::Update_4af940);
NFS_BIND_CODE(0x004b9810, nfs::audio::EAXCommon_MsgPlayMiscSound);
NFS_DIAGNOSTIC_CODE(0x004b9810, nfs::audio::EAXCommon_MsgPlayMiscSound);
NFS_BIND_CODE(0x004b9900, nfs::audio::Play_4b9900);
NFS_DIAGNOSTIC_CODE(0x004b9900, nfs::audio::Play_4b9900);
NFS_BIND_CODE(0x004b9ab0, nfs::audio::Fire_4b9ab0);
NFS_DIAGNOSTIC_CODE(0x004b9ab0, nfs::audio::Fire_4b9ab0);
NFS_BIND_CODE(0x004af9b0, nfs::audio::CommonStatus_4af9b0);
NFS_DIAGNOSTIC_CODE(0x004af9b0, nfs::audio::CommonStatus_4af9b0);
