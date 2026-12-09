#include "game/audio/state/sound_state_managers_e0_700.h"
#include "core/hook.h"

namespace nfs::audio {

void* NFS_THISCALL ConstructStateManager_4d9d10(void* self) {
    return static_cast<SoundStateManager8986E0*>(self)->Construct();
}

void NFS_THISCALL DestroyStateManager_4d9d30(void* self) {
    static_cast<SoundStateManager8986E0*>(self)->Destroy();
}

void* DeleteStateManager8986E0Arguments(SoundStateManager8986E0* self,
                                     const volatile unsigned* flags) {
    return self->Delete(*flags);
}

__attribute__((naked, noipa))
void* NFS_THISCALL DeleteStateManager_4e6080(void*, unsigned) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $4"
        : : [body] "i"(&DeleteStateManager8986E0Arguments) : "memory");
}

void NFS_THISCALL EnterStateManager_4e60a0(void* self, unsigned) {
    static_cast<SoundStateManager8986E0*>(self)->EnterWorld();
}

void* NFS_THISCALL ConstructStateManager_4d9d40(void* self) {
    return static_cast<SoundStateManager898700*>(self)->Construct();
}

void NFS_THISCALL DestroyStateManager_4d9d60(void* self) {
    static_cast<SoundStateManager898700*>(self)->Destroy();
}

void* DeleteStateManager898700Arguments(SoundStateManager898700* self,
                                     const volatile unsigned* flags) {
    return self->Delete(*flags);
}

__attribute__((naked, noipa))
void* NFS_THISCALL DeleteStateManager_4e60d0(void*, unsigned) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $4"
        : : [body] "i"(&DeleteStateManager898700Arguments) : "memory");
}

void NFS_THISCALL EnterStateManager_4e60f0(void* self, unsigned) {
    static_cast<SoundStateManager898700*>(self)->EnterWorld();
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004d9d10, nfs::audio::ConstructStateManager_4d9d10);
NFS_DIAGNOSTIC_CODE(0x004d9d10, nfs::audio::ConstructStateManager_4d9d10);
NFS_BIND_CODE(0x004d9d30, nfs::audio::DestroyStateManager_4d9d30);
NFS_DIAGNOSTIC_CODE(0x004d9d30, nfs::audio::DestroyStateManager_4d9d30);
NFS_BIND_CODE(0x004e6080, nfs::audio::DeleteStateManager_4e6080);
NFS_DIAGNOSTIC_CODE(0x004e6080, nfs::audio::DeleteStateManager_4e6080);
NFS_BIND_CODE(0x004e60a0, nfs::audio::EnterStateManager_4e60a0);
NFS_DIAGNOSTIC_CODE(0x004e60a0, nfs::audio::EnterStateManager_4e60a0);
NFS_BIND_CODE(0x004d9d40, nfs::audio::ConstructStateManager_4d9d40);
NFS_DIAGNOSTIC_CODE(0x004d9d40, nfs::audio::ConstructStateManager_4d9d40);
NFS_BIND_CODE(0x004d9d60, nfs::audio::DestroyStateManager_4d9d60);
NFS_DIAGNOSTIC_CODE(0x004d9d60, nfs::audio::DestroyStateManager_4d9d60);
NFS_BIND_CODE(0x004e60d0, nfs::audio::DeleteStateManager_4e60d0);
NFS_DIAGNOSTIC_CODE(0x004e60d0, nfs::audio::DeleteStateManager_4e60d0);
NFS_BIND_CODE(0x004e60f0, nfs::audio::EnterStateManager_4e60f0);
NFS_DIAGNOSTIC_CODE(0x004e60f0, nfs::audio::EnterStateManager_4e60f0);
