#include "game/lua/input/chunk_execution.h"
#include "core/hook.h"

namespace nfs::lua {
int __attribute__((naked, noipa)) FinishChunk_619760() {
    asm volatile("push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: "i"(&ChunkExecution::Finish) : "memory");
}
void __attribute__((naked, noipa)) ReportChunk_616730() {
    asm volatile("push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: "i"(&ChunkExecution::Report) : "memory");
}
}  // namespace nfs::lua
NFS_BIND_CODE(0x0061c620, nfs::lua::ChunkExecution::ExecuteFile);
NFS_DIAGNOSTIC_CODE(0x0061c620, nfs::lua::ChunkExecution::ExecuteFile);
NFS_BIND_CODE(0x0061c680, nfs::lua::ChunkExecution::ExecuteBuffer);
NFS_DIAGNOSTIC_CODE(0x0061c680, nfs::lua::ChunkExecution::ExecuteBuffer);
NFS_BIND_CODE(0x00619760, nfs::lua::FinishChunk_619760);
NFS_DIAGNOSTIC_CODE(0x00619760, nfs::lua::FinishChunk_619760);
NFS_BIND_CODE(0x00616730, nfs::lua::ReportChunk_616730);
NFS_DIAGNOSTIC_CODE(0x00616730, nfs::lua::ReportChunk_616730);

NFS_BIND_CODE(0x0061c700, nfs::lua::ChunkExecution::ExecuteText);
NFS_DIAGNOSTIC_CODE(0x0061c700, nfs::lua::ChunkExecution::ExecuteText);
