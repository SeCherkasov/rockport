#include "game/audio/state/marker_sound_state_manager.h"
#include "core/hook.h"

namespace nfs::audio {

void* NFS_THISCALL ConstructMarkerStateManager_4d9c10(void* self) {
    return static_cast<MarkerSoundStateManager*>(self)->Construct();
}

void NFS_THISCALL DestroyMarkerStateManager_4d9c40(void* self) {
    static_cast<MarkerSoundStateManager*>(self)->Destroy();
}

void* DeleteMarkerArguments(MarkerSoundStateManager* self,
                            const volatile unsigned* flags) {
    return self->Delete(*flags);
}

void* PickMarkerArguments(MarkerSoundStateManager* self,
                         const volatile unsigned* query) {
    return self->PickMarker(*query);
}

void UpdateMarkerArguments(MarkerSoundStateManager* self,
                           const volatile unsigned* step) {
    self->Update(*step);
}

// Borrow the real original ESP+4 cell, rather than a by-value C++ copy.
__attribute__((naked)) void* NFS_THISCALL DeleteMarkerStateManager_4e5d80(void*, unsigned) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $4"
        : : [body] "i"(&DeleteMarkerArguments));
}

__attribute__((naked)) void* NFS_THISCALL PickMarker_4d9c60(void*, void*) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $4"
        : : [body] "i"(&PickMarkerArguments));
}

__attribute__((naked)) void NFS_THISCALL UpdateMarkerStateManager_4fa330(void*, unsigned) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $4"
        : : [body] "i"(&UpdateMarkerArguments));
}

void NFS_THISCALL EnterMarkerStateManager_4e6050(void* self, unsigned) {
    static_cast<MarkerSoundStateManager*>(self)->EnterWorld();
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004d9c10, nfs::audio::ConstructMarkerStateManager_4d9c10);
NFS_DIAGNOSTIC_CODE(0x004d9c10, nfs::audio::ConstructMarkerStateManager_4d9c10);
NFS_BIND_CODE(0x004d9c40, nfs::audio::DestroyMarkerStateManager_4d9c40);
NFS_DIAGNOSTIC_CODE(0x004d9c40, nfs::audio::DestroyMarkerStateManager_4d9c40);
NFS_BIND_CODE(0x004e5d80, nfs::audio::DeleteMarkerStateManager_4e5d80);
NFS_DIAGNOSTIC_CODE(0x004e5d80, nfs::audio::DeleteMarkerStateManager_4e5d80);
NFS_BIND_CODE(0x004e6050, nfs::audio::EnterMarkerStateManager_4e6050);
NFS_DIAGNOSTIC_CODE(0x004e6050, nfs::audio::EnterMarkerStateManager_4e6050);
NFS_BIND_CODE(0x004d9c60, nfs::audio::PickMarker_4d9c60);
NFS_DIAGNOSTIC_CODE(0x004d9c60, nfs::audio::PickMarker_4d9c60);
NFS_BIND_CODE(0x004fa330, nfs::audio::UpdateMarkerStateManager_4fa330);
NFS_DIAGNOSTIC_CODE(0x004fa330, nfs::audio::UpdateMarkerStateManager_4fa330);
