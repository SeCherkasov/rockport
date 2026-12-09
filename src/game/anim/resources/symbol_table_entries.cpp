#include "game/anim/resources/symbol_table.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

namespace nfs::sweep05 {
unsigned NFS_THISCALL HashStringMod_492130Body(void* self, const char* name) {
    return static_cast<nfs::anim::AnimationSymbolTable*>(self)->BucketFor(name);
}
NFS_KEEP_ECX_THISCALL_R(1, unsigned, HashStringMod_492130,
                        (void*, const char*), HashStringMod_492130Body)
}  // namespace nfs::sweep05

namespace nfs::anim {
struct SymbolTableEntries {
    static unsigned Find(AnimationSymbolTable* self, const volatile unsigned* words) {
        return self->FindArguments(words);
    }
    static void Remove(AnimationSymbolTable* self, const volatile unsigned* words) {
        self->RemoveArguments(words);
    }
};
__attribute__((naked)) unsigned NFS_THISCALL FindNamed_492440(void*, const char*, unsigned char*) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; push %%ecx; call %P0; add $8,%%esp; ret $8"
                 :: "i"(&SymbolTableEntries::Find));
}
__attribute__((naked)) void NFS_THISCALL Remove_4922f0(void*, const char*) {
    asm volatile("lea 4(%%esp),%%eax; push %%ecx; push %%eax; push %%ecx; call %P0; add $8,%%esp; pop %%ecx; ret $4"
                 :: "i"(&SymbolTableEntries::Remove));
}
void NFS_THISCALL Clear_492540(void* self) { static_cast<AnimationSymbolTable*>(self)->Clear(); }
}  // namespace nfs::anim
NFS_BIND_CODE(0x00492440, nfs::anim::FindNamed_492440);
NFS_DIAGNOSTIC_CODE(0x00492440, nfs::anim::FindNamed_492440);
NFS_BIND_CODE(0x004922f0, nfs::anim::Remove_4922f0);
NFS_DIAGNOSTIC_CODE(0x004922f0, nfs::anim::Remove_4922f0);
NFS_BIND_CODE(0x00492540, nfs::anim::Clear_492540);
NFS_DIAGNOSTIC_CODE(0x00492540, nfs::anim::Clear_492540);
NFS_BIND_CODE(0x00492130, nfs::sweep05::HashStringMod_492130);
NFS_DIAGNOSTIC_CODE(0x00492130, nfs::sweep05::HashStringMod_492130);
