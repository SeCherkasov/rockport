#include "game/lua/input/binary_chunk_validation.h"
#include "core/hook.h"

namespace nfs::lua {
// Expected size in ESI, load in EAX, original S+4 label borrowed through ReadByte.
void __attribute__((naked, noipa)) TestSize_614a10(const char*) {
    asm volatile("lea 4(%%esp),%%edx\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\tadd $12,%%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\tret"
        :: "i"(&BinaryChunkValidation::CheckSizeIncoming) : "memory");
}
void __attribute__((naked, noipa)) EndOfFile_614220() {
    asm volatile("push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&BinaryChunkValidation::UnexpectedEnd) : "memory");
}
void __attribute__((naked, noipa)) LoadSignature_6149c0() {
    asm volatile("push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&BinaryChunkValidation::ReadSignature) : "memory");
}
void __attribute__((naked, noipa)) LoadHeader_614a40() {
    asm volatile("push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&BinaryChunkValidation::ReadHeader) : "memory");
}
void* __attribute__((naked, noipa)) LoadChunk_615820() {
    asm volatile("push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&BinaryChunkValidation::LoadChunk) : "memory");
}
}  // namespace nfs::lua
NFS_BIND_CODE(0x00614220, nfs::lua::EndOfFile_614220);
NFS_DIAGNOSTIC_CODE(0x00614220, nfs::lua::EndOfFile_614220);
NFS_BIND_CODE(0x006149c0, nfs::lua::LoadSignature_6149c0);
NFS_DIAGNOSTIC_CODE(0x006149c0, nfs::lua::LoadSignature_6149c0);
NFS_BIND_CODE(0x00614a40, nfs::lua::LoadHeader_614a40);
NFS_DIAGNOSTIC_CODE(0x00614a40, nfs::lua::LoadHeader_614a40);
NFS_BIND_CODE(0x00615820, nfs::lua::LoadChunk_615820);
NFS_DIAGNOSTIC_CODE(0x00615820, nfs::lua::LoadChunk_615820);

NFS_BIND_CODE(0x00614a10, nfs::lua::TestSize_614a10);
NFS_DIAGNOSTIC_CODE(0x00614a10, nfs::lua::TestSize_614a10);
