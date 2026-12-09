#include "game/lua/bindings/script_racer_progress.h"
#include "core/hook.h"

namespace nfs::lua {
// Only the second input is borrowed across callbacks. Computation stays C++.
void __attribute__((naked, noipa)) ScriptRacerProgress::ReachCheckpoint(void*, int) {
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\t"
        "subl $12,%%esp\n\tleal 8(%%ebp),%%eax\n\tpushl %%eax\n\tcall %P[body]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [body] "i"(&ScriptRacerProgress::ReachCheckpointIncoming) : "memory");
}
void __attribute__((naked, noipa)) ScriptRacerProgress::CompleteLap(void*, int) {
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\t"
        "subl $12,%%esp\n\tleal 8(%%ebp),%%eax\n\tpushl %%eax\n\tcall %P[body]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [body] "i"(&ScriptRacerProgress::CompleteLapIncoming) : "memory");
}
} // namespace nfs::lua

// The legacy SetRacerLapsLeft registration supplies two words, but native604DB0
// consumes only the first. Preserve its record reply without inventing a write.
NFS_BIND_CODE(0x00604db0, nfs::lua::ScriptRacerProgress::Record);
NFS_DIAGNOSTIC_CODE(0x00604db0, nfs::lua::ScriptRacerProgress::Record);
NFS_BIND_CODE(0x00604de0, nfs::lua::ScriptRacerProgress::Character);
NFS_DIAGNOSTIC_CODE(0x00604de0, nfs::lua::ScriptRacerProgress::Character);

NFS_BIND_CODE(0x0060db60, nfs::lua::ScriptRacerProgress::Element);
NFS_DIAGNOSTIC_CODE(0x0060db60, nfs::lua::ScriptRacerProgress::Element);
NFS_BIND_CODE(0x0060e200, nfs::lua::ScriptRacerProgress::CompleteChallenge);
NFS_DIAGNOSTIC_CODE(0x0060e200, nfs::lua::ScriptRacerProgress::CompleteChallenge);
NFS_BIND_CODE(0x00611540, nfs::lua::ScriptRacerProgress::DetachCamera);
NFS_DIAGNOSTIC_CODE(0x00611540, nfs::lua::ScriptRacerProgress::DetachCamera);
NFS_BIND_CODE(0x006117f0, nfs::lua::ScriptRacerProgress::ReachCheckpoint);
NFS_DIAGNOSTIC_CODE(0x006117f0, nfs::lua::ScriptRacerProgress::ReachCheckpoint);
NFS_BIND_CODE(0x00611e20, nfs::lua::ScriptRacerProgress::IsHuman);
NFS_DIAGNOSTIC_CODE(0x00611e20, nfs::lua::ScriptRacerProgress::IsHuman);

NFS_BIND_CODE(0x00611850, nfs::lua::ScriptRacerProgress::CompleteLap);
NFS_DIAGNOSTIC_CODE(0x00611850, nfs::lua::ScriptRacerProgress::CompleteLap);
NFS_BIND_CODE(0x006051f0, nfs::lua::ScriptRacerProgress::AllFinished);
NFS_DIAGNOSTIC_CODE(0x006051f0, nfs::lua::ScriptRacerProgress::AllFinished);
