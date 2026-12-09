#if defined(__i386__)
#include "game/audio/controllers/master_volume_sound_detail.h"
#include "game/audio/controllers/sound_controller_delete_entry.h"
namespace nfs::audio {
void* NFS_THISCALL ConstructMasterVolume_4b5990(void* self) { return static_cast<MasterVolumeSoundController*>(self)->Construct(); }
void NFS_THISCALL UpdateMasterVolume_4b59f0(void* self, unsigned) { static_cast<MasterVolumeSoundController*>(self)->Update(); }
void* MasterVolumeCreateArguments(volatile unsigned* placed) { return MasterVolumeSoundController::Create(*placed); }
__attribute__((naked)) void* Make_4befa0(unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&MasterVolumeCreateArguments));
}

void NFS_THISCALL MasterVolumeSoundController::DestroyEntry(MasterVolumeSoundController* self) {
    self->Destroy();
}

const void* NFS_THISCALL MasterVolumeSoundController::FactoryTag(const MasterVolumeSoundController*) {
    return reinterpret_cast<const void*>(NFS_AT(data_008EE76C));
}

const char* NFS_THISCALL MasterVolumeSoundController::FactoryClassName(const MasterVolumeSoundController*) {
    return *reinterpret_cast<const char* const*>(NFS_AT(data_008EE770));
}

__attribute__((naked, noipa))
void NFS_THISCALL MasterVolumeSoundController::EmptySlot1c(MasterVolumeSoundController*) {
    asm volatile("ret");
}
}  // namespace nfs::audio
NFS_BIND_CODE(0x004b5990, nfs::audio::ConstructMasterVolume_4b5990);
NFS_DIAGNOSTIC_CODE(0x004b5990, nfs::audio::ConstructMasterVolume_4b5990);
NFS_BIND_CODE(0x004b59f0, nfs::audio::UpdateMasterVolume_4b59f0);
NFS_DIAGNOSTIC_CODE(0x004b59f0, nfs::audio::UpdateMasterVolume_4b59f0);
NFS_BIND_CODE(0x004befa0, nfs::audio::Make_4befa0);
NFS_DIAGNOSTIC_CODE(0x004befa0, nfs::audio::Make_4befa0);
NFS_BIND_CODE(0x004b59c0, nfs::audio::MasterVolumeSoundController::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x004b59c0, nfs::audio::MasterVolumeSoundController::DestroyEntry);
NFS_BIND_CODE(0x004bf0d0, nfs::audio::DeleteSoundControllerEntry<nfs::audio::MasterVolumeSoundController>);
NFS_DIAGNOSTIC_CODE(0x004bf0d0, nfs::audio::DeleteSoundControllerEntry<nfs::audio::MasterVolumeSoundController>);
NFS_BIND_CODE(0x004b5970, nfs::audio::MasterVolumeSoundController::FactoryTag);
NFS_DIAGNOSTIC_CODE(0x004b5970, nfs::audio::MasterVolumeSoundController::FactoryTag);
NFS_BIND_CODE(0x004b5980, nfs::audio::MasterVolumeSoundController::FactoryClassName);
NFS_DIAGNOSTIC_CODE(0x004b5980, nfs::audio::MasterVolumeSoundController::FactoryClassName);
NFS_BIND_CODE(0x004b59e0, nfs::audio::MasterVolumeSoundController::EmptySlot1c);
NFS_DIAGNOSTIC_CODE(0x004b59e0, nfs::audio::MasterVolumeSoundController::EmptySlot1c);

#endif
