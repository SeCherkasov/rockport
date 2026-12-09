#include "game/audio/state/player_car_sound_state_detail.h"
namespace nfs::audio {
void* NFS_THISCALL ConstructPlayerCarStateManager_4d9740(void* self) { return static_cast<PlayerCarSoundStateManager*>(self)->Construct(); }
void NFS_THISCALL DestroyPlayerCarStateManager_4d9760(void* self) { static_cast<PlayerCarSoundStateManager*>(self)->Destroy(); }
void* DeletePlayerCarStateArguments(PlayerCarSoundStateManager* self, const volatile unsigned* flags) { return self->Delete(*flags); }
__attribute__((naked)) void* NFS_THISCALL DeletePlayerCarStateManager_4e5a60(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [body] "i"(&DeletePlayerCarStateArguments));
}
__attribute__((naked)) void NFS_THISCALL UpdatePlayerCarStateManager_4d9770(void*, unsigned) {
    // Native is a five-byte tail jump; keep the actual incoming packet.
    asm volatile("jmp %P[update]" : : [update] "i"(&CSTATEMGR_Base::UpdateParamsEntry));
}
void NFS_THISCALL EnterPlayerCarStateManager_4f2e90(void* self, unsigned) { static_cast<PlayerCarSoundStateManager*>(self)->EnterWorld(); }
bool NFS_THISCALL PlayerCarChainIsUnnamed_4f2e50(void* self) { return static_cast<PlayerCarSoundStateManager*>(self)->ChainIsUnnamed(); }
}
NFS_BIND_CODE(0x004d9740, nfs::audio::ConstructPlayerCarStateManager_4d9740);
NFS_DIAGNOSTIC_CODE(0x004d9740, nfs::audio::ConstructPlayerCarStateManager_4d9740);
NFS_BIND_CODE(0x004d9760, nfs::audio::DestroyPlayerCarStateManager_4d9760);
NFS_DIAGNOSTIC_CODE(0x004d9760, nfs::audio::DestroyPlayerCarStateManager_4d9760);
NFS_BIND_CODE(0x004e5a60, nfs::audio::DeletePlayerCarStateManager_4e5a60);
NFS_DIAGNOSTIC_CODE(0x004e5a60, nfs::audio::DeletePlayerCarStateManager_4e5a60);
NFS_BIND_CODE(0x004d9770, nfs::audio::UpdatePlayerCarStateManager_4d9770);
NFS_DIAGNOSTIC_CODE(0x004d9770, nfs::audio::UpdatePlayerCarStateManager_4d9770);
NFS_BIND_CODE(0x004f2e90, nfs::audio::EnterPlayerCarStateManager_4f2e90);
NFS_DIAGNOSTIC_CODE(0x004f2e90, nfs::audio::EnterPlayerCarStateManager_4f2e90);
NFS_BIND_CODE(0x004f2e50, nfs::audio::PlayerCarChainIsUnnamed_4f2e50);
NFS_DIAGNOSTIC_CODE(0x004f2e50, nfs::audio::PlayerCarChainIsUnnamed_4f2e50);
