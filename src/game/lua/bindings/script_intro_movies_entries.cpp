#include "game/lua/bindings/script_intro_movies.h"
#include "core/hook.h"

namespace nfs::lua {
__attribute__((naked, noipa)) void ScriptIntroMovies::BeginSafehouseIntro(void*) {
    // Native construction reuses the caller's activity cell as its unwind word.
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\t"
        "subl $12,%%esp\n\tleal 8(%%ebp),%%eax\n\tpushl %%eax\n\tcall %P[callee]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [callee] "i"(&ScriptIntroMovies::BeginSafehouseIncoming) : "memory");
}
} // namespace nfs::lua

NFS_BIND_CODE(0x00605560, nfs::lua::ScriptIntroMovies::BeginSafehouseIntro);
NFS_DIAGNOSTIC_CODE(0x00605560, nfs::lua::ScriptIntroMovies::BeginSafehouseIntro);
NFS_BIND_CODE(0x006124e0, nfs::lua::ScriptIntroMovies::PlayTutorial);
NFS_DIAGNOSTIC_CODE(0x006124e0, nfs::lua::ScriptIntroMovies::PlayTutorial);
