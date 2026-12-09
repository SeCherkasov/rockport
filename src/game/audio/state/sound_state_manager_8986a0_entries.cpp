#include "game/audio/state/sound_state_manager_8986a0.h"
#include "core/hook.h"

namespace nfs::audio {

void* NFS_THISCALL ConstructStateManager_4d9b80(void* self) {
    return static_cast<SoundStateManager8986A0*>(self)->Construct();
}

void NFS_THISCALL DestroyStateManager_4d9ba0(void* self) {
    static_cast<SoundStateManager8986A0*>(self)->Destroy();
}

void* DeleteStateManagerArguments(SoundStateManager8986A0* self,
                                const volatile unsigned* flags) {
    return self->Delete(*flags);
}

__attribute__((naked)) void* NFS_THISCALL DeleteStateManager_4e5d60(void*, unsigned) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $4"
        : : [body] "i"(&DeleteStateManagerArguments));
}

void NFS_THISCALL EnterStateManager_4f3090(void* self, unsigned) {
    static_cast<SoundStateManager8986A0*>(self)->EnterWorld();
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004d9b80, nfs::audio::ConstructStateManager_4d9b80);
NFS_DIAGNOSTIC_CODE(0x004d9b80, nfs::audio::ConstructStateManager_4d9b80);
NFS_BIND_CODE(0x004d9ba0, nfs::audio::DestroyStateManager_4d9ba0);
NFS_DIAGNOSTIC_CODE(0x004d9ba0, nfs::audio::DestroyStateManager_4d9ba0);
NFS_BIND_CODE(0x004e5d60, nfs::audio::DeleteStateManager_4e5d60);
NFS_DIAGNOSTIC_CODE(0x004e5d60, nfs::audio::DeleteStateManager_4e5d60);
NFS_BIND_CODE(0x004f3090, nfs::audio::EnterStateManager_4f3090);
NFS_DIAGNOSTIC_CODE(0x004f3090, nfs::audio::EnterStateManager_4f3090);
