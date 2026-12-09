#include "game/anim/world_scene/basic_world_entity.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::anim {
struct BasicWorldEntityEntries {
    static bool Configure(CBasicWorldAnimEntity* self, volatile unsigned* words) { return self->ConfigureArguments(words); }
    static CBasicWorldAnimEntity* Delete(CBasicWorldAnimEntity* self, const volatile unsigned* word) { return self->DeleteArgument(*word); }
};
static unsigned GetBasicWorldKey(const CBasicWorldAnimEntity* self) { return self->GetKey(); }
static unsigned GetBasicWorldFlags(const CBasicWorldAnimEntity* self) { return self->GetFlags(); }
static AnimationSpace* GetBasicWorldSpace(const CBasicWorldAnimEntity* self) { return self->GetSpace(); }
static void* GetBasicWorldModel(const CBasicWorldAnimEntity* self) { return self->GetModel(); }

// These native leaf entries retain incoming ECX/EDX as well as their full EAX result.
#define BASIC_WORLD_GETTER(Return, Name, Bridge) \
    __attribute__((naked)) Return NFS_THISCALL Name(void*) { \
        asm volatile("push %%edx; push %%ecx; push %%ecx; call %P0; add $4,%%esp; pop %%ecx; pop %%edx; ret" :: "i"(&Bridge)); \
    }
BASIC_WORLD_GETTER(unsigned, BasicWorldEntity_GetKey, GetBasicWorldKey)
BASIC_WORLD_GETTER(unsigned, BasicWorldEntity_GetFlags, GetBasicWorldFlags)
BASIC_WORLD_GETTER(AnimationSpace*, BasicWorldEntity_GetSpace, GetBasicWorldSpace)
BASIC_WORLD_GETTER(void*, BasicWorldEntity_GetModel, GetBasicWorldModel)
#undef BASIC_WORLD_GETTER

// Native no-op slots read neither the object nor the elapsed argument cell.
__attribute__((naked)) void NFS_THISCALL BasicWorldEntity_Restart(void*, unsigned) { asm volatile("ret $4"); }
__attribute__((naked)) void NFS_THISCALL BasicWorldEntity_Update(void*, unsigned) { asm volatile("ret $4"); }

static CBasicWorldAnimEntity* InitializeBasicWorld(CBasicWorldAnimEntity* self) {
    return self->Initialize();
}
__attribute__((naked)) void* NFS_THISCALL Construct_446850(void*) {
    asm volatile("push %%edx; push %%ecx; call %P0; add $4,%%esp; pop %%edx; xor %%ecx,%%ecx; ret"
                 :: "i"(&InitializeBasicWorld));
}
void NFS_THISCALL Release_4468b0(void* self) { static_cast<CBasicWorldAnimEntity*>(self)->Cleanup(); }
void NFS_THISCALL Destroy_449ff0(void* self) { static_cast<CBasicWorldAnimEntity*>(self)->Destroy(); }
__attribute__((naked)) bool NFS_THISCALL Setup_44a070(void*, unsigned char*, void*) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; push %%ecx; call %P0; add $8,%%esp; ret $8"
                 :: "i"(&BasicWorldEntityEntries::Configure));
}
__attribute__((naked)) void* NFS_THISCALL Delete_44c9c0(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; push %%ecx; call %P0; add $8,%%esp; ret $4"
                 :: "i"(&BasicWorldEntityEntries::Delete));
}
}  // namespace nfs::anim
NFS_BIND_CODE(0x00446870, nfs::anim::BasicWorldEntity_GetKey);
NFS_DIAGNOSTIC_CODE(0x00446870, nfs::anim::BasicWorldEntity_GetKey);
NFS_BIND_CODE(0x00446880, nfs::anim::BasicWorldEntity_GetFlags);
NFS_DIAGNOSTIC_CODE(0x00446880, nfs::anim::BasicWorldEntity_GetFlags);
NFS_BIND_CODE(0x00446890, nfs::anim::BasicWorldEntity_GetSpace);
NFS_DIAGNOSTIC_CODE(0x00446890, nfs::anim::BasicWorldEntity_GetSpace);
NFS_BIND_CODE(0x004468a0, nfs::anim::BasicWorldEntity_GetModel);
NFS_DIAGNOSTIC_CODE(0x004468a0, nfs::anim::BasicWorldEntity_GetModel);
NFS_BIND_CODE(0x004468f0, nfs::anim::BasicWorldEntity_Restart);
NFS_DIAGNOSTIC_CODE(0x004468f0, nfs::anim::BasicWorldEntity_Restart);
NFS_BIND_CODE(0x00446900, nfs::anim::BasicWorldEntity_Update);
NFS_DIAGNOSTIC_CODE(0x00446900, nfs::anim::BasicWorldEntity_Update);
NFS_BIND_CODE(0x00446850, nfs::anim::Construct_446850);
NFS_DIAGNOSTIC_CODE(0x00446850, nfs::anim::Construct_446850);
NFS_BIND_CODE(0x004468b0, nfs::anim::Release_4468b0);
NFS_DIAGNOSTIC_CODE(0x004468b0, nfs::anim::Release_4468b0);
NFS_BIND_CODE(0x00449ff0, nfs::anim::Destroy_449ff0);
NFS_DIAGNOSTIC_CODE(0x00449ff0, nfs::anim::Destroy_449ff0);
NFS_BIND_CODE(0x0044a070, nfs::anim::Setup_44a070);
NFS_DIAGNOSTIC_CODE(0x0044a070, nfs::anim::Setup_44a070);
NFS_BIND_CODE(0x0044c9c0, nfs::anim::Delete_44c9c0);
NFS_DIAGNOSTIC_CODE(0x0044c9c0, nfs::anim::Delete_44c9c0);
