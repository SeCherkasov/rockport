#include "game/anim/resources/symbol_table.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::anim {
struct SymbolResolverEntries {
    static AnimationSymbolResolver* Register(AnimationSymbolTable* self, const volatile unsigned* word) {
        return self->RegisterResolverArgument(word);
    }
    static void Unregister(AnimationSymbolTable* self, const volatile unsigned* word) {
        self->UnregisterResolverArgument(word);
    }
};

__attribute__((naked)) void* NFS_THISCALL PushFront_4923b0(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; push %%ecx; call %P0; add $8,%%esp; ret $4"
                 :: "i"(&SymbolResolverEntries::Register));
}
__attribute__((naked)) void NFS_THISCALL Remove_4923f0(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; push %%ecx; call %P0; add $8,%%esp; ret $4"
                 :: "i"(&SymbolResolverEntries::Unregister));
}
}  // namespace nfs::anim
NFS_BIND_CODE(0x004923b0, nfs::anim::PushFront_4923b0);
NFS_DIAGNOSTIC_CODE(0x004923b0, nfs::anim::PushFront_4923b0);
NFS_BIND_CODE(0x004923f0, nfs::anim::Remove_4923f0);
NFS_DIAGNOSTIC_CODE(0x004923f0, nfs::anim::Remove_4923f0);
