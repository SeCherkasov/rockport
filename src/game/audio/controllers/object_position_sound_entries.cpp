#if defined(__i386__)
#include "game/audio/controllers/object_position_sound_detail.h"
#include "game/audio/controllers/sound_controller_delete_entry.h"
#include "game/runtime/original_data/objects.h"
namespace nfs::audio {
void* NFS_THISCALL ConstructObjectPosition_4bf270(void* self) { return static_cast<ObjectPositionSoundController*>(self)->Construct(); }
void ObjectPositionNearerArguments(ObjectPositionSoundController* self, volatile unsigned* word) { self->SelectNearer(*word); }
void NFS_THISCALL SFXCTL_3DObjPos_UpdateDoppler(void* self, unsigned, unsigned) { static_cast<ObjectPositionSoundController*>(self)->UpdateDoppler(); }
void ObjectPositionUpdateArguments(ObjectPositionSoundController* self, const volatile unsigned* word) { self->Update(*word); }
#define OBJECT_POSITION_FRONT(bridge) \
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t" \
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4\n\t" : : "i"(&bridge))
__attribute__((naked)) void NFS_THISCALL PickNearer_4b6030(void*, unsigned) { OBJECT_POSITION_FRONT(ObjectPositionNearerArguments); }
__attribute__((naked)) void NFS_THISCALL UpdateParams_4c6250(void*, unsigned) { OBJECT_POSITION_FRONT(ObjectPositionUpdateArguments); }
unsigned NFS_THISCALL ClearObjectPositionSources(void* self) { return static_cast<ObjectPositionSoundController*>(self)->ClearSources(); }
void NFS_THISCALL DestroyObjectPositionController(void* self) {
    static_cast<ObjectPositionSoundController*>(self)->Destroy();
}

const void* NFS_THISCALL ObjectPositionSoundController::FactoryTag(const ObjectPositionSoundController*) {
    return reinterpret_cast<const void*>(NFS_AT(data_008EE784, 0xc));
}

const char* NFS_THISCALL ObjectPositionSoundController::FactoryClassName(const ObjectPositionSoundController*) {
    return *reinterpret_cast<const char* const*>(NFS_AT(data_008EE794));
}

template <class Pointer, std::size_t FieldOffset>
__attribute__((naked, noipa))
Pointer NFS_THISCALL ObjectPositionSoundController::StoreSourcePointer(ObjectPositionSoundController*, Pointer) {
    // Return the exact pointer word copied from the original argument cell.
    asm volatile("movl 4(%%esp),%%eax\n\tmovl %%eax,%c0(%%ecx)\n\tret $4"
                 : : "i"(FieldOffset) : "eax", "memory");
}
}  // namespace nfs::audio
#undef OBJECT_POSITION_FRONT
NFS_BIND_CODE(0x004bf270, nfs::audio::ConstructObjectPosition_4bf270);
NFS_DIAGNOSTIC_CODE(0x004bf270, nfs::audio::ConstructObjectPosition_4bf270);
NFS_BIND_CODE(0x004b5d50, nfs::audio::DestroyObjectPositionController);
NFS_DIAGNOSTIC_CODE(0x004b5d50, nfs::audio::DestroyObjectPositionController);
NFS_BIND_CODE(0x004bf2b0, nfs::audio::DeleteSoundControllerEntry<nfs::audio::ObjectPositionSoundController>);
NFS_DIAGNOSTIC_CODE(0x004bf2b0, nfs::audio::DeleteSoundControllerEntry<nfs::audio::ObjectPositionSoundController>);
NFS_BIND_CODE(0x004b5d30, nfs::audio::ObjectPositionSoundController::FactoryTag);
NFS_DIAGNOSTIC_CODE(0x004b5d30, nfs::audio::ObjectPositionSoundController::FactoryTag);
NFS_BIND_CODE(0x004b5d40, nfs::audio::ObjectPositionSoundController::FactoryClassName);
NFS_DIAGNOSTIC_CODE(0x004b5d40, nfs::audio::ObjectPositionSoundController::FactoryClassName);
NFS_BIND_CODE(0x004b6030, nfs::audio::PickNearer_4b6030);
NFS_DIAGNOSTIC_CODE(0x004b6030, nfs::audio::PickNearer_4b6030);
NFS_BIND_CODE(0x004b60f0, nfs::audio::ObjectPositionSoundController::StoreSourcePointer<const float*, offsetof(nfs::audio::ObjectPositionSoundController, position)>);
NFS_DIAGNOSTIC_CODE(0x004b60f0, nfs::audio::ObjectPositionSoundController::StoreSourcePointer<const float*, offsetof(nfs::audio::ObjectPositionSoundController, position)>);
NFS_BIND_CODE(0x004b6100, nfs::audio::ObjectPositionSoundController::StoreSourcePointer<const void*, offsetof(nfs::audio::ObjectPositionSoundController, unk_2c)>);
NFS_DIAGNOSTIC_CODE(0x004b6100, nfs::audio::ObjectPositionSoundController::StoreSourcePointer<const void*, offsetof(nfs::audio::ObjectPositionSoundController, unk_2c)>);
NFS_BIND_CODE(0x004b6110, nfs::audio::ObjectPositionSoundController::StoreSourcePointer<const float*, offsetof(nfs::audio::ObjectPositionSoundController, referencePosition)>);
NFS_DIAGNOSTIC_CODE(0x004b6110, nfs::audio::ObjectPositionSoundController::StoreSourcePointer<const float*, offsetof(nfs::audio::ObjectPositionSoundController, referencePosition)>);
NFS_BIND_CODE(0x004b6120, nfs::audio::ClearObjectPositionSources);
NFS_DIAGNOSTIC_CODE(0x004b6120, nfs::audio::ClearObjectPositionSources);
NFS_BIND_CODE(0x004c6250, nfs::audio::UpdateParams_4c6250);
NFS_DIAGNOSTIC_CODE(0x004c6250, nfs::audio::UpdateParams_4c6250);
NFS_BIND_CODE(0x004bf2e0, nfs::audio::SFXCTL_3DObjPos_UpdateDoppler);
NFS_DIAGNOSTIC_CODE(0x004bf2e0, nfs::audio::SFXCTL_3DObjPos_UpdateDoppler);

#endif
