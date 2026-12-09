#include "game/audio/controllers/physics_sound_controller.h"
#include "game/audio/controllers/sound_controller_delete_entry.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::audio {
void* NFS_THISCALL Construct_4c59d0(void* self) {
    return static_cast<PhysicsSoundController*>(self)->Construct();
}
void NFS_THISCALL Destroy_4b4e40(void* self) {
    static_cast<PhysicsSoundController*>(self)->Destroy();
}
unsigned NFS_THISCALL AttachAndLink_4b4ee0(void* self, unsigned* source) {
    return static_cast<PhysicsSoundController*>(self)->AttachSource(source);
}
void* NFS_THISCALL Configure_4b4f00(void* self) {
    return static_cast<PhysicsSoundController*>(self)->Configure();
}
long double NFS_THISCALL PhysicsSmoothedSlip(void* self) {
    return static_cast<PhysicsSoundController*>(self)->SmoothedSlip();
}
int NFS_THISCALL PackMeasures_4bde50(void* self) {
    return static_cast<PhysicsSoundController*>(self)->PackMeasures();
}
void PhysicsUpdateArguments(PhysicsSoundController* self, volatile unsigned* word) {
    self->Update(*word);
}
// Native 4c8740 reuses physical S4 as latch scratch; delete reads flags late.
#define PHYSICS_ARGUMENT_FRONT(bridge) \
    asm volatile("lea 4(%%esp),%%eax\n\t" \
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t" \
                 "call %P0\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t" \
                 "ret $4\n\t" : : "i"(&bridge))
__attribute__((naked)) void NFS_THISCALL UpdateParams_4c8740(void*, unsigned) {
    PHYSICS_ARGUMENT_FRONT(PhysicsUpdateArguments);
}
}  // namespace nfs::audio
#undef PHYSICS_ARGUMENT_FRONT

NFS_BIND_CODE(0x004c59d0, nfs::audio::Construct_4c59d0);
NFS_DIAGNOSTIC_CODE(0x004c59d0, nfs::audio::Construct_4c59d0);
NFS_BIND_CODE(0x004b4e40, nfs::audio::Destroy_4b4e40);
NFS_DIAGNOSTIC_CODE(0x004b4e40, nfs::audio::Destroy_4b4e40);
NFS_BIND_CODE(0x004b4ee0, nfs::audio::AttachAndLink_4b4ee0);
NFS_DIAGNOSTIC_CODE(0x004b4ee0, nfs::audio::AttachAndLink_4b4ee0);
NFS_BIND_CODE(0x004b4f00, nfs::audio::Configure_4b4f00);
NFS_DIAGNOSTIC_CODE(0x004b4f00, nfs::audio::Configure_4b4f00);
NFS_BIND_CODE(0x004b4ed0, nfs::audio::PhysicsSmoothedSlip);
NFS_DIAGNOSTIC_CODE(0x004b4ed0, nfs::audio::PhysicsSmoothedSlip);
NFS_BIND_CODE(0x004bde20, nfs::audio::DeleteSoundControllerEntry<nfs::audio::PhysicsSoundController>);
NFS_DIAGNOSTIC_CODE(0x004bde20, nfs::audio::DeleteSoundControllerEntry<nfs::audio::PhysicsSoundController>);
NFS_BIND_CODE(0x004bde50, nfs::audio::PackMeasures_4bde50);
NFS_DIAGNOSTIC_CODE(0x004bde50, nfs::audio::PackMeasures_4bde50);
NFS_BIND_CODE(0x004c8740, nfs::audio::UpdateParams_4c8740);
NFS_DIAGNOSTIC_CODE(0x004c8740, nfs::audio::UpdateParams_4c8740);
