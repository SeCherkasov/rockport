#include "game/lua/bindings/script_cinematic_requests.h"
#include "core/hook.h"

// Both commands borrow their caller's actual argument words across allocation.
#define NFS_CINEMATIC_INCOMING(target) \
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t" \
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\t" \
        "subl $12,%%esp\n\tleal 8(%%ebp),%%eax\n\tpushl %%eax\n\tcall %P[callee]\n\t" \
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret" \
        : : [callee] "i"(target) : "memory")

namespace nfs::lua {
__attribute__((naked, noipa)) void ScriptCinematicRequests::SetCamera(
    const char*, const char*) {
    NFS_CINEMATIC_INCOMING(&ScriptCinematicRequests::SetCameraIncoming);
}
__attribute__((naked, noipa)) void ScriptCinematicRequests::PlaySequence(
    void*, const char*, const char*, int, const char*, const char*) {
    NFS_CINEMATIC_INCOMING(&ScriptCinematicRequests::PlaySequenceIncoming);
}
} // namespace nfs::lua
#undef NFS_CINEMATIC_INCOMING

NFS_BIND_CODE(0x00604a50, nfs::lua::ScriptCinematicRequests::SetCamera);
NFS_DIAGNOSTIC_CODE(0x00604a50, nfs::lua::ScriptCinematicRequests::SetCamera);
NFS_BIND_CODE(0x00604b80, nfs::lua::ScriptCinematicRequests::PlaySequence);
NFS_DIAGNOSTIC_CODE(0x00604b80, nfs::lua::ScriptCinematicRequests::PlaySequence);
