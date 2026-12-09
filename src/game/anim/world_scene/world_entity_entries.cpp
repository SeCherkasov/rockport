#include "game/anim/world_scene/world_entity.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::anim {
struct WorldEntityEntries {
    static bool Configure(CWorldAnimEntity* self, volatile unsigned* words) { return self->ConfigureArguments(words); }
    static void Update(CWorldAnimEntity* self, const volatile unsigned* word) { self->UpdateArgument(*word); }
    static CWorldAnimEntity* Delete(CWorldAnimEntity* self, const volatile unsigned* word) { return self->DeleteArgument(*word); }
    static void** Rewind(CWorldAnimEntity* self) { return self->PrepareRewind(); }
};
static CWorldAnimEntity* Initialize(CWorldAnimEntity* self) { return self->Initialize(); }
__attribute__((naked)) CWorldAnimEntity* NFS_THISCALL WorldEntity_Initialize(void*) {
    asm volatile("push %%edx; push %%ecx; call %P0; add $4,%%esp; pop %%edx; xor %%ecx,%%ecx; ret" :: "i"(&Initialize));
}
void NFS_THISCALL WorldEntity_Destroy(void* self) { static_cast<CWorldAnimEntity*>(self)->Destroy(); }
void NFS_THISCALL WorldEntity_Cleanup(void* self) { static_cast<CWorldAnimEntity*>(self)->Cleanup(); }
__attribute__((naked)) bool NFS_THISCALL WorldEntity_Configure(void*, void*, void*) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; push %%ecx; call %P0; add $8,%%esp; ret $8" :: "i"(&WorldEntityEntries::Configure));
}
__attribute__((naked)) void NFS_THISCALL WorldEntity_Update(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; push %%ecx; call %P0; add $8,%%esp; ret $4" :: "i"(&WorldEntityEntries::Update));
}
__attribute__((naked)) CWorldAnimEntity* NFS_THISCALL WorldEntity_Delete(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; push %%ecx; call %P0; add $8,%%esp; ret $4" :: "i"(&WorldEntityEntries::Delete));
}
// Preserve the original stack word and tail-dispatch it, rather than giving a
// guessed signature to the current slot +18 implementation.
__attribute__((naked)) void NFS_THISCALL WorldEntity_Rewind(void*, unsigned) {
    asm volatile("push %%ecx; push %%ecx; call %P0; add $4,%%esp; pop %%ecx; mov %%ecx,%%edx; jmp *0x18(%%eax)" :: "i"(&WorldEntityEntries::Rewind));
}
}  // namespace nfs::anim
NFS_BIND_CODE(0x00446c90, nfs::anim::WorldEntity_Initialize);
NFS_DIAGNOSTIC_CODE(0x00446c90, nfs::anim::WorldEntity_Initialize);
NFS_BIND_CODE(0x0044f2f0, nfs::anim::WorldEntity_Destroy);
NFS_DIAGNOSTIC_CODE(0x0044f2f0, nfs::anim::WorldEntity_Destroy);
NFS_BIND_CODE(0x0044f340, nfs::anim::WorldEntity_Configure);
NFS_DIAGNOSTIC_CODE(0x0044f340, nfs::anim::WorldEntity_Configure);
NFS_BIND_CODE(0x0044df50, nfs::anim::WorldEntity_Cleanup);
NFS_DIAGNOSTIC_CODE(0x0044df50, nfs::anim::WorldEntity_Cleanup);
NFS_BIND_CODE(0x0044c9e0, nfs::anim::WorldEntity_Rewind);
NFS_DIAGNOSTIC_CODE(0x0044c9e0, nfs::anim::WorldEntity_Rewind);
NFS_BIND_CODE(0x0044ca00, nfs::anim::WorldEntity_Update);
NFS_DIAGNOSTIC_CODE(0x0044ca00, nfs::anim::WorldEntity_Update);
NFS_BIND_CODE(0x00450630, nfs::anim::WorldEntity_Delete);
NFS_DIAGNOSTIC_CODE(0x00450630, nfs::anim::WorldEntity_Delete);
