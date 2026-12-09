#include "game/audio/controllers/ai_physics_sound_controller.h"
#include "game/audio/controllers/sound_controller_delete_entry.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::audio {
void* NFS_THISCALL Construct_4c5b10(void* self) {
    return static_cast<AIPhysicsSoundController*>(self)->Construct();
}
unsigned NFS_THISCALL AttachAndLink_4b5000(void* self, unsigned* source) {
    return static_cast<AIPhysicsSoundController*>(self)->AttachSource(source);
}
void NFS_THISCALL ConfigureThenSetup_4b5020(void* self) {
    static_cast<AIPhysicsSoundController*>(self)->Configure();
}
long double NFS_THISCALL SFXCTL_AIPhysics_GenDeltaRPM(void* self) {
    return static_cast<AIPhysicsSoundController*>(self)->GenerateRPMDelta();
}
int NFS_THISCALL StepCount_4b51e0(void* self) {
    return static_cast<AIPhysicsSoundController*>(self)->GearFromSpeed();
}
void NFS_THISCALL SFXCTL_AIPhysics_UpdateGear(void* self) {
    static_cast<AIPhysicsSoundController*>(self)->UpdateGear();
}
void NFS_THISCALL SFXCTL_AIPhysics_UpdateRPM(void* self, unsigned) {
    static_cast<AIPhysicsSoundController*>(self)->UpdateRPM();
}
void NFS_THISCALL RememberAIModeSource(void* self, void* source) {
    static_cast<AIPhysicsSoundController*>(self)->RememberModeSource(source);
}
unsigned NFS_THISCALL ClassifyAIModeSource(void*, unsigned flag) {
    return AIPhysicsSoundController::ClassifySource(flag);
}
void AIPhysicsUpdateArguments(AIPhysicsSoundController* self, volatile unsigned* word) {
    self->Update(*word);
}
#define AI_PHYSICS_ARGUMENT_FRONT(bridge) \
    asm volatile("lea 4(%%esp),%%eax\n\t" \
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t" \
                 "call %P0\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t" \
                 "ret $4\n\t" : : "i"(&bridge))
__attribute__((naked)) void NFS_THISCALL UpdateParams_4c8b40(void*, unsigned) {
    AI_PHYSICS_ARGUMENT_FRONT(AIPhysicsUpdateArguments);
}
}
namespace nfs::math {
void NFS_THISCALL PublishClampedRatio(void* self, unsigned) {
    static_cast<audio::AIPhysicsSoundController*>(self)->UpdateAcceleration();
}
void NFS_THISCALL SFXCTL_AIPhysics_UpdateTorque(void* self, unsigned) {
    static_cast<audio::AIPhysicsSoundController*>(self)->UpdateTorque();
}
}
namespace nfs::audio {
void NFS_THISCALL DestroyAIPhysicsSound(AIPhysicsSoundController* self) {
    self->Destroy();
}
}
#undef AI_PHYSICS_ARGUMENT_FRONT

NFS_BIND_CODE(0x004c5b10, nfs::audio::Construct_4c5b10);
NFS_DIAGNOSTIC_CODE(0x004c5b10, nfs::audio::Construct_4c5b10);
NFS_BIND_CODE(0x004b4f90, nfs::audio::DestroyAIPhysicsSound);
NFS_DIAGNOSTIC_CODE(0x004b4f90, nfs::audio::DestroyAIPhysicsSound);
NFS_BIND_CODE(0x004be0f0, nfs::audio::DeleteSoundControllerEntry<nfs::audio::AIPhysicsSoundController>);
NFS_DIAGNOSTIC_CODE(0x004be0f0, nfs::audio::DeleteSoundControllerEntry<nfs::audio::AIPhysicsSoundController>);
NFS_BIND_CODE(0x004b5000, nfs::audio::AttachAndLink_4b5000);
NFS_DIAGNOSTIC_CODE(0x004b5000, nfs::audio::AttachAndLink_4b5000);
NFS_BIND_CODE(0x004b5020, nfs::audio::ConfigureThenSetup_4b5020);
NFS_DIAGNOSTIC_CODE(0x004b5020, nfs::audio::ConfigureThenSetup_4b5020);
NFS_BIND_CODE(0x004b5040, nfs::audio::SFXCTL_AIPhysics_GenDeltaRPM);
NFS_DIAGNOSTIC_CODE(0x004b5040, nfs::audio::SFXCTL_AIPhysics_GenDeltaRPM);
NFS_BIND_CODE(0x004b5150, nfs::math::PublishClampedRatio);
NFS_DIAGNOSTIC_CODE(0x004b5150, nfs::math::PublishClampedRatio);
NFS_BIND_CODE(0x004b51e0, nfs::audio::StepCount_4b51e0);
NFS_DIAGNOSTIC_CODE(0x004b51e0, nfs::audio::StepCount_4b51e0);
NFS_BIND_CODE(0x004b5290, nfs::audio::SFXCTL_AIPhysics_UpdateGear);
NFS_DIAGNOSTIC_CODE(0x004b5290, nfs::audio::SFXCTL_AIPhysics_UpdateGear);
NFS_BIND_CODE(0x004be120, nfs::audio::SFXCTL_AIPhysics_UpdateRPM);
NFS_DIAGNOSTIC_CODE(0x004be120, nfs::audio::SFXCTL_AIPhysics_UpdateRPM);
NFS_BIND_CODE(0x004be2b0, nfs::math::SFXCTL_AIPhysics_UpdateTorque);
NFS_DIAGNOSTIC_CODE(0x004be2b0, nfs::math::SFXCTL_AIPhysics_UpdateTorque);
NFS_BIND_CODE(0x004c8b40, nfs::audio::UpdateParams_4c8b40);
NFS_DIAGNOSTIC_CODE(0x004c8b40, nfs::audio::UpdateParams_4c8b40);
NFS_BIND_CODE(0x004b5260, nfs::audio::RememberAIModeSource);
NFS_DIAGNOSTIC_CODE(0x004b5260, nfs::audio::RememberAIModeSource);
NFS_BIND_CODE(0x004b5240, nfs::audio::ClassifyAIModeSource);
NFS_DIAGNOSTIC_CODE(0x004b5240, nfs::audio::ClassifyAIModeSource);
