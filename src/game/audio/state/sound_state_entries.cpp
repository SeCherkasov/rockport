#include "game/audio/state/sound_state_manager.h"
#include "core/hook.h"
#include "core/original.h"

namespace {
using Word = unsigned __attribute__((may_alias));
unsigned Bits(const float& value) { return *reinterpret_cast<const volatile Word*>(&value); }
}

namespace nfs::audio {
void* NFS_THISCALL Construct_4b0fa0(void* self) {
    return static_cast<SoundStateTrigger*>(self)->Construct();
}
void NFS_THISCALL SndAITrigger_Initialize(void* self, int count) {
    static_cast<SoundStateTrigger*>(self)->Initialize(reinterpret_cast<const unsigned&>(count));
}
void NFS_THISCALL Update_4b1040(void* self, float sample, float elapsed) {
    static_cast<SoundStateTrigger*>(self)->Update(Bits(sample), Bits(elapsed));
}
void NFS_THISCALL ActivateSoundStateTrigger(void* self) {
    static_cast<SoundStateTrigger*>(self)->Activate();
}
void NFS_THISCALL DeactivateSoundStateTrigger(void* self) {
    static_cast<SoundStateTrigger*>(self)->Deactivate();
}
void* NFS_THISCALL SndAIStateManager_SndAIStateManager(void* self) {
    return static_cast<SoundStateManager*>(self)->Construct();
}
void NFS_THISCALL Destroy_4b12b0(void* self) {
    static_cast<SoundStateManager*>(self)->Destroy();
}
void NFS_THISCALL SndAIStateManager_Initialize(void* self, unsigned owner) {
    static_cast<SoundStateManager*>(self)->Initialize(owner);
}
void NFS_THISCALL Push_4b14b0(void* self, int state) {
    static_cast<SoundStateManager*>(self)->PushState(__builtin_bit_cast(unsigned, state));
}
void NFS_THISCALL SndAIStateManager_Update(void* self, unsigned elapsed) {
    static_cast<SoundStateManager*>(self)->Update(elapsed);
}
void NFS_THISCALL PickState_4ba7b0(void* self, unsigned) {
    static_cast<SoundStateManager*>(self)->SelectState();
}
}  // namespace nfs::audio

namespace nfs::math {
void NFS_THISCALL PublishReadinessFlags(const void* self, char* result) {
    static_cast<const audio::SoundStateManager*>(self)->ReadinessFlags(result);
}
}  // namespace nfs::math

NFS_BIND_CODE(0x004b0fa0, nfs::audio::Construct_4b0fa0);
NFS_DIAGNOSTIC_CODE(0x004b0fa0, nfs::audio::Construct_4b0fa0);
NFS_BIND_CODE(0x004b0ff0, nfs::audio::SndAITrigger_Initialize);
NFS_DIAGNOSTIC_CODE(0x004b0ff0, nfs::audio::SndAITrigger_Initialize);
NFS_BIND_CODE(0x004b1040, nfs::audio::Update_4b1040);
NFS_DIAGNOSTIC_CODE(0x004b1040, nfs::audio::Update_4b1040);
NFS_BIND_CODE(0x004b1020, nfs::audio::ActivateSoundStateTrigger);
NFS_DIAGNOSTIC_CODE(0x004b1020, nfs::audio::ActivateSoundStateTrigger);
NFS_BIND_CODE(0x004b1030, nfs::audio::DeactivateSoundStateTrigger);
NFS_DIAGNOSTIC_CODE(0x004b1030, nfs::audio::DeactivateSoundStateTrigger);
NFS_BIND_CODE(0x004b1110, nfs::audio::SndAIStateManager_SndAIStateManager);
NFS_DIAGNOSTIC_CODE(0x004b1110, nfs::audio::SndAIStateManager_SndAIStateManager);
NFS_BIND_CODE(0x004b12b0, nfs::audio::Destroy_4b12b0);
NFS_DIAGNOSTIC_CODE(0x004b12b0, nfs::audio::Destroy_4b12b0);
NFS_BIND_CODE(0x004b1340, nfs::audio::SndAIStateManager_Initialize);
NFS_DIAGNOSTIC_CODE(0x004b1340, nfs::audio::SndAIStateManager_Initialize);
NFS_BIND_CODE(0x004b14b0, nfs::audio::Push_4b14b0);
NFS_DIAGNOSTIC_CODE(0x004b14b0, nfs::audio::Push_4b14b0);
NFS_BIND_CODE(0x004c4380, nfs::audio::SndAIStateManager_Update);
NFS_DIAGNOSTIC_CODE(0x004c4380, nfs::audio::SndAIStateManager_Update);
NFS_BIND_CODE(0x004ba7b0, nfs::audio::PickState_4ba7b0);
NFS_DIAGNOSTIC_CODE(0x004ba7b0, nfs::audio::PickState_4ba7b0);
NFS_BIND_CODE(0x004b14e0, nfs::math::PublishReadinessFlags);
NFS_DIAGNOSTIC_CODE(0x004b14e0, nfs::math::PublishReadinessFlags);
