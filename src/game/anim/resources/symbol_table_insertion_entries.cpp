#include "game/anim/resources/symbol_table.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::anim {
struct SymbolInsertionEntries {
    static void Insert(AnimationSymbolTable* self, const volatile unsigned* words) {
        self->InsertArguments(words);
    }
    static char* Add(AnimationSymbolTable* self, const volatile unsigned* words) {
        return self->AddArguments(words);
    }
};
__attribute__((naked)) char* NFS_THISCALL AddSymbol_492290(void*, const char*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; push %%ecx; call %P0; add $8,%%esp; ret $8"
                 :: "i"(&SymbolInsertionEntries::Add));
}
}  // namespace nfs::anim
namespace nfs::sweep39 {
__attribute__((naked)) void NFS_THISCALL EAGL4_SymbolPool_Insert(void*, const char*, void*) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; push %%ecx; call %P0; add $8,%%esp; ret $8"
                 :: "i"(&nfs::anim::SymbolInsertionEntries::Insert));
}
}  // namespace nfs::sweep39
NFS_BIND_CODE(0x00492290, nfs::anim::AddSymbol_492290);
NFS_DIAGNOSTIC_CODE(0x00492290, nfs::anim::AddSymbol_492290);
NFS_BIND_CODE(0x00492160, nfs::sweep39::EAGL4_SymbolPool_Insert);
NFS_DIAGNOSTIC_CODE(0x00492160, nfs::sweep39::EAGL4_SymbolPool_Insert);
