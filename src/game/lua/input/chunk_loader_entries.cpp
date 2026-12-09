#include "game/lua/input/chunk_loader.h"
#include "core/hook.h"
namespace nfs::lua {
int ChunkLoader::Load(ValueStack*, ChunkReader*, void*, const char*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&LoadIncoming) : "memory");
}
int __attribute__((naked, noipa)) FileError_6166c0() {
    asm volatile("push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: "i"(&ChunkLoader::ReportFileError) : "memory");
}
}  // namespace nfs::lua
NFS_BIND_CODE(0x0061c3f0, nfs::lua::ChunkLoader::Load);
NFS_DIAGNOSTIC_CODE(0x0061c3f0, nfs::lua::ChunkLoader::Load);
NFS_BIND_CODE(0x0061c490, nfs::lua::ChunkLoader::LoadFile);
NFS_DIAGNOSTIC_CODE(0x0061c490, nfs::lua::ChunkLoader::LoadFile);
NFS_BIND_CODE(0x0061c5f0, nfs::lua::ChunkLoader::LoadBuffer);
NFS_DIAGNOSTIC_CODE(0x0061c5f0, nfs::lua::ChunkLoader::LoadBuffer);
NFS_BIND_CODE(0x006166c0, nfs::lua::FileError_6166c0);
NFS_DIAGNOSTIC_CODE(0x006166c0, nfs::lua::FileError_6166c0);
