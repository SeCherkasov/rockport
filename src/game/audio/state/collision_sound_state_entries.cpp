#include "game/audio/state/collision_sound_state_detail.h"
namespace nfs::audio {
namespace {
// Native4E5D4B..51 captures the table before publishing the one-word packet.
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void OpenCollisionState(void* state) {
    asm volatile("mov %[state],%%ecx\n\tmov (%%ecx),%%eax\n\tpush $1\n\tcall *4(%%eax)"
        : : [state] "m"(state)
        : "eax","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
}
void CollisionSoundStateManager::EnterWorld() {
    for(unsigned remaining=10;remaining!=0;--remaining) OpenCollisionState(CSTATEMGR_Base_CreateState(this,0,1));
    static_cast<volatile CollisionSoundStateManager*>(this)->enteredWorld=1;
}
void* NFS_THISCALL ConstructCollisionStateManager_4d9920(void* self) { return static_cast<CollisionSoundStateManager*>(self)->Construct(); }
void NFS_THISCALL DestroyCollisionStateManager_4d9940(void* self) { static_cast<CollisionSoundStateManager*>(self)->Destroy(); }
void* DeleteCollisionStateArguments(CollisionSoundStateManager* self,const volatile unsigned* flags) { return self->Delete(*flags); }
__attribute__((naked)) void* NFS_THISCALL DeleteCollisionStateManager_4e5d10(void*,unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4" : : [body] "i"(&DeleteCollisionStateArguments));
}
__attribute__((naked)) void NFS_THISCALL UpdateCollisionStateManager_4d9950(void*,unsigned) {
    asm volatile("jmp %P[update]" : : [update] "i"(&CSTATEMGR_Base::UpdateParamsEntry));
}
void NFS_THISCALL EnterCollisionStateManager_4e5d30(void* self,unsigned) { static_cast<CollisionSoundStateManager*>(self)->EnterWorld(); }
void* GetFreeCollisionStateArguments(CollisionSoundStateManager* self,volatile unsigned* word) { return self->GetFreeState(*word); }
__attribute__((naked)) void* NFS_THISCALL GetFreeCollisionState_4d9a30(void*,void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4" : : [body] "i"(&GetFreeCollisionStateArguments));
}
}
NFS_BIND_CODE(0x004d9920, nfs::audio::ConstructCollisionStateManager_4d9920);
NFS_DIAGNOSTIC_CODE(0x004d9920, nfs::audio::ConstructCollisionStateManager_4d9920);
NFS_BIND_CODE(0x004d9940, nfs::audio::DestroyCollisionStateManager_4d9940);
NFS_DIAGNOSTIC_CODE(0x004d9940, nfs::audio::DestroyCollisionStateManager_4d9940);
NFS_BIND_CODE(0x004e5d10, nfs::audio::DeleteCollisionStateManager_4e5d10);
NFS_DIAGNOSTIC_CODE(0x004e5d10, nfs::audio::DeleteCollisionStateManager_4e5d10);
NFS_BIND_CODE(0x004d9950, nfs::audio::UpdateCollisionStateManager_4d9950);
NFS_DIAGNOSTIC_CODE(0x004d9950, nfs::audio::UpdateCollisionStateManager_4d9950);
NFS_BIND_CODE(0x004e5d30, nfs::audio::EnterCollisionStateManager_4e5d30);
NFS_DIAGNOSTIC_CODE(0x004e5d30, nfs::audio::EnterCollisionStateManager_4e5d30);
NFS_BIND_CODE(0x004d9a30, nfs::audio::GetFreeCollisionState_4d9a30);
NFS_DIAGNOSTIC_CODE(0x004d9a30, nfs::audio::GetFreeCollisionState_4d9a30);
