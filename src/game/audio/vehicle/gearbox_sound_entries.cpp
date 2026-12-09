#include "game/audio/vehicle/gearbox_sound.h"
#include "core/hook.h"

namespace nfs::audio {
void NFS_THISCALL CARSFX_Shift_PlayShiftSnd(void* self) {
    static_cast<GearboxSound*>(self)->PlayShift();
}
void NFS_THISCALL PlayAttributeShift_4ec860(void* self) {
    static_cast<GearboxSound*>(self)->PlayAttributeShift();
}
void NFS_THISCALL CARSFX_Shift_PlayGearWhine(void* self) {
    static_cast<GearboxSound*>(self)->PlayWhine();
}
void NFS_THISCALL CARSFX_Shift_PlayDisengageSnd(void* self) {
    static_cast<GearboxSound*>(self)->PlayDisengage();
}
void NFS_THISCALL MakeShiftDisengageVoice_4ec690(void* self) {
    static_cast<GearboxSound*>(self)->PlaySecondDisengage();
}
void NFS_THISCALL Build_4eca10(void* self) {
    static_cast<GearboxSound*>(self)->BuildExtraVoice();
}
void NFS_THISCALL Dismantle_4f33b0(void* self, int /*unused*/) {
    static_cast<GearboxSound*>(self)->Update();
}
void NFS_THISCALL PublishLimitByKind_4d9f60(void* self) {
    static_cast<GearboxSound*>(self)->PublishLimit();
}
void* NFS_THISCALL MarkPackedStateDirty_4d9fd0(void* self) {
    return static_cast<GearboxSound*>(self)->MarkPackedStateDirty();
}
void NFS_THISCALL ReleaseSlots_4da0e0(void* self) {
    static_cast<GearboxSound*>(self)->SilenceVoices();
}
void NFS_THISCALL Release7_4e6560(void* self) {
    static_cast<GearboxSound*>(self)->ReleaseVoices();
}
void NFS_THISCALL PushAttribValues_4e8690(void* self) {
    static_cast<GearboxSound*>(self)->PublishAttributes();
}
void NFS_THISCALL StartBrakeMash_4ecdb0(void* self) {
    static_cast<GearboxSound*>(self)->PlayBrakeMash();
}
void NFS_THISCALL Destruct_4f5550(void* self) {
    static_cast<GearboxSound*>(self)->Destroy();
}
void* NFS_THISCALL Delete_4f7a40(void* self, unsigned flags) {
    return static_cast<GearboxSound*>(self)->Delete(flags);
}
}  // namespace nfs::audio

namespace nfs::sweep26 {
void* NFS_THISCALL Construct_4f5500(void* self) {
    return static_cast<audio::GearboxSound*>(self)->Initialize();
}
}  // namespace nfs::sweep26

NFS_BIND_CODE(0x004ecb20, nfs::audio::CARSFX_Shift_PlayShiftSnd);
NFS_DIAGNOSTIC_CODE(0x004ecb20, nfs::audio::CARSFX_Shift_PlayShiftSnd);
NFS_BIND_CODE(0x004ec860, nfs::audio::PlayAttributeShift_4ec860);
NFS_DIAGNOSTIC_CODE(0x004ec860, nfs::audio::PlayAttributeShift_4ec860);
NFS_BIND_CODE(0x004ec2f0, nfs::audio::CARSFX_Shift_PlayGearWhine);
NFS_DIAGNOSTIC_CODE(0x004ec2f0, nfs::audio::CARSFX_Shift_PlayGearWhine);
NFS_BIND_CODE(0x004ec4c0, nfs::audio::CARSFX_Shift_PlayDisengageSnd);
NFS_DIAGNOSTIC_CODE(0x004ec4c0, nfs::audio::CARSFX_Shift_PlayDisengageSnd);
NFS_BIND_CODE(0x004ec690, nfs::audio::MakeShiftDisengageVoice_4ec690);
NFS_DIAGNOSTIC_CODE(0x004ec690, nfs::audio::MakeShiftDisengageVoice_4ec690);
NFS_BIND_CODE(0x004eca10, nfs::audio::Build_4eca10);
NFS_DIAGNOSTIC_CODE(0x004eca10, nfs::audio::Build_4eca10);
NFS_BIND_CODE(0x004f33b0, nfs::audio::Dismantle_4f33b0);
NFS_DIAGNOSTIC_CODE(0x004f33b0, nfs::audio::Dismantle_4f33b0);
NFS_BIND_CODE(0x004f5500, nfs::sweep26::Construct_4f5500);
NFS_DIAGNOSTIC_CODE(0x004f5500, nfs::sweep26::Construct_4f5500);
NFS_BIND_CODE(0x004d9f60, nfs::audio::PublishLimitByKind_4d9f60);
NFS_DIAGNOSTIC_CODE(0x004d9f60, nfs::audio::PublishLimitByKind_4d9f60);
NFS_BIND_CODE(0x004d9fd0, nfs::audio::MarkPackedStateDirty_4d9fd0);
NFS_DIAGNOSTIC_CODE(0x004d9fd0, nfs::audio::MarkPackedStateDirty_4d9fd0);
NFS_BIND_CODE(0x004da0e0, nfs::audio::ReleaseSlots_4da0e0);
NFS_DIAGNOSTIC_CODE(0x004da0e0, nfs::audio::ReleaseSlots_4da0e0);
NFS_BIND_CODE(0x004e6560, nfs::audio::Release7_4e6560);
NFS_DIAGNOSTIC_CODE(0x004e6560, nfs::audio::Release7_4e6560);
NFS_BIND_CODE(0x004e8690, nfs::audio::PushAttribValues_4e8690);
NFS_DIAGNOSTIC_CODE(0x004e8690, nfs::audio::PushAttribValues_4e8690);
NFS_BIND_CODE(0x004ecdb0, nfs::audio::StartBrakeMash_4ecdb0);
NFS_DIAGNOSTIC_CODE(0x004ecdb0, nfs::audio::StartBrakeMash_4ecdb0);
NFS_BIND_CODE(0x004f5550, nfs::audio::Destruct_4f5550);
NFS_DIAGNOSTIC_CODE(0x004f5550, nfs::audio::Destruct_4f5550);
NFS_BIND_CODE(0x004f7a40, nfs::audio::Delete_4f7a40);
NFS_DIAGNOSTIC_CODE(0x004f7a40, nfs::audio::Delete_4f7a40);
