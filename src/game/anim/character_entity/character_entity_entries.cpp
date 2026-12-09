#include "game/anim/character_entity/character_entity.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::anim {
struct CharacterEntityEntries {
    static bool Configure(CBasicCharacterAnimEntity* self, const volatile unsigned* words) { return self->ConfigureArguments(words); }
    static void FindBone(CBasicCharacterAnimEntity* self, const volatile unsigned* words) { self->FindWorldBonePositionArguments(words); }
    static CBasicCharacterAnimEntity* Delete(CBasicCharacterAnimEntity* self, const volatile unsigned* word) { return self->DeleteArgument(*word); }
    static void** Restart(CBasicCharacterAnimEntity* self) { return self->PrepareRestart(); }
    static void Update(CBasicCharacterAnimEntity* self, const volatile unsigned* word) { self->UpdateArgument(*word); }
    static void Render(CBasicCharacterAnimEntity* self, const volatile unsigned* words) { self->RenderArguments(words); }
};
static unsigned GetCharacterKey(const CBasicCharacterAnimEntity* self) { return self->GetKey(); }
static unsigned GetCharacterFlags(const CBasicCharacterAnimEntity* self) { return self->GetFlags(); }
static CharacterEntitySpace* GetCharacterSpace(const CBasicCharacterAnimEntity* self) { return self->GetSpace(); }
static void* GetCharacterModel(const CBasicCharacterAnimEntity* self) { return self->GetModel(); }

// These native leaf entries retain incoming ECX/EDX and return the full EAX word.
#define CHARACTER_ENTITY_GETTER(Return, Name, Bridge) \
    __attribute__((naked)) Return NFS_THISCALL Name(void*) { \
        asm volatile("push %%edx; push %%ecx; push %%ecx; call %P0; add $4,%%esp; pop %%ecx; pop %%edx; ret" :: "i"(&Bridge)); \
    }
CHARACTER_ENTITY_GETTER(unsigned, CharacterEntity_GetKey, GetCharacterKey)
CHARACTER_ENTITY_GETTER(unsigned, CharacterEntity_GetFlags, GetCharacterFlags)
CHARACTER_ENTITY_GETTER(CharacterEntitySpace*, CharacterEntity_GetSpace, GetCharacterSpace)
CHARACTER_ENTITY_GETTER(void*, CharacterEntity_GetModel, GetCharacterModel)
#undef CHARACTER_ENTITY_GETTER

static CBasicCharacterAnimEntity* Initialize(CBasicCharacterAnimEntity* self) { return self->Initialize(); }
__attribute__((naked)) CBasicCharacterAnimEntity* NFS_THISCALL CharacterEntity_Initialize(void*) {
    asm volatile("push %%ecx; call %P0; add $4,%%esp; xor %%ecx,%%ecx; mov $-1,%%edx; ret" :: "i"(&Initialize));
}
void NFS_THISCALL CharacterEntity_Destroy(void* self) { static_cast<CBasicCharacterAnimEntity*>(self)->Destroy(); }
void NFS_THISCALL CharacterEntity_Cleanup(void* self) { static_cast<CBasicCharacterAnimEntity*>(self)->Cleanup(); }
__attribute__((naked)) bool NFS_THISCALL CharacterEntity_Configure(void*, void*, void*) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; push %%ecx; call %P0; add $8,%%esp; ret $8" :: "i"(&CharacterEntityEntries::Configure));
}
__attribute__((naked)) void NFS_THISCALL CharacterEntity_FindWorldBonePosition(void*, int, float*) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; push %%ecx; call %P0; add $8,%%esp; ret $8" :: "i"(&CharacterEntityEntries::FindBone));
}
__attribute__((naked)) CBasicCharacterAnimEntity* NFS_THISCALL CharacterEntity_Delete(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; push %%ecx; call %P0; add $8,%%esp; ret $4" :: "i"(&CharacterEntityEntries::Delete));
}
__attribute__((naked)) void NFS_THISCALL CharacterEntity_Update(void*, float) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; push %%ecx; call %P0; add $8,%%esp; ret $4" :: "i"(&CharacterEntityEntries::Update));
}
__attribute__((naked)) void NFS_THISCALL CharacterEntity_Render(void*, void*, int) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; push %%ecx; call %P0; add $8,%%esp; ret $8" :: "i"(&CharacterEntityEntries::Render));
}
// Preserve the original argument cell for the current slot +18 implementation.
__attribute__((naked)) void NFS_THISCALL CharacterEntity_Restart(void*, unsigned) {
    asm volatile("push %%edx; push %%ecx; push %%ecx; call %P0; add $4,%%esp; pop %%ecx; pop %%edx; jmp *0x18(%%eax)" :: "i"(&CharacterEntityEntries::Restart));
}
}  // namespace nfs::anim
NFS_BIND_CODE(0x00446620, nfs::anim::CharacterEntity_GetKey);
NFS_DIAGNOSTIC_CODE(0x00446620, nfs::anim::CharacterEntity_GetKey);
NFS_BIND_CODE(0x00446630, nfs::anim::CharacterEntity_GetFlags);
NFS_DIAGNOSTIC_CODE(0x00446630, nfs::anim::CharacterEntity_GetFlags);
NFS_BIND_CODE(0x00446640, nfs::anim::CharacterEntity_GetSpace);
NFS_DIAGNOSTIC_CODE(0x00446640, nfs::anim::CharacterEntity_GetSpace);
NFS_BIND_CODE(0x00446650, nfs::anim::CharacterEntity_GetModel);
NFS_DIAGNOSTIC_CODE(0x00446650, nfs::anim::CharacterEntity_GetModel);
NFS_BIND_CODE(0x004465e0, nfs::anim::CharacterEntity_Initialize);
NFS_DIAGNOSTIC_CODE(0x004465e0, nfs::anim::CharacterEntity_Initialize);
NFS_BIND_CODE(0x0044c5e0, nfs::anim::CharacterEntity_Configure);
NFS_DIAGNOSTIC_CODE(0x0044c5e0, nfs::anim::CharacterEntity_Configure);
NFS_BIND_CODE(0x0044f220, nfs::anim::CharacterEntity_Cleanup);
NFS_DIAGNOSTIC_CODE(0x0044f220, nfs::anim::CharacterEntity_Cleanup);
NFS_BIND_CODE(0x004505e0, nfs::anim::CharacterEntity_Destroy);
NFS_DIAGNOSTIC_CODE(0x004505e0, nfs::anim::CharacterEntity_Destroy);
NFS_BIND_CODE(0x00450990, nfs::anim::CharacterEntity_Delete);
NFS_DIAGNOSTIC_CODE(0x00450990, nfs::anim::CharacterEntity_Delete);
NFS_BIND_CODE(0x004466d0, nfs::anim::CharacterEntity_Restart);
NFS_DIAGNOSTIC_CODE(0x004466d0, nfs::anim::CharacterEntity_Restart);
NFS_BIND_CODE(0x004499e0, nfs::anim::CharacterEntity_Update);
NFS_DIAGNOSTIC_CODE(0x004499e0, nfs::anim::CharacterEntity_Update);
NFS_BIND_CODE(0x00449cf0, nfs::anim::CharacterEntity_Render);
NFS_DIAGNOSTIC_CODE(0x00449cf0, nfs::anim::CharacterEntity_Render);
NFS_BIND_CODE(0x004467a0, nfs::anim::CharacterEntity_FindWorldBonePosition);
NFS_DIAGNOSTIC_CODE(0x004467a0, nfs::anim::CharacterEntity_FindWorldBonePosition);
