#include "game/lua/input/binary_chunk_writer.h"
#include "core/hook.h"

namespace nfs::lua {
int Dump_60e430(void* state, void* writer, void* data) {
    return BinaryChunkWriter::WriteTop(static_cast<ValueStack*>(state),
        reinterpret_cast<BinaryChunkWrite*>(writer), data);
}

void BinaryChunkWriter::WriteChunk(ValueStack*, FunctionPrototype*, BinaryChunkWrite*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&WriteChunkIncoming) : "memory");
}
int __attribute__((naked, noipa)) DumpBlock_606dc0() {
    asm volatile("lea 4(%%esp),%%ecx\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\tadd $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        :: "i"(&BinaryChunkWriter::WriteBlock) : "memory");
}
int __attribute__((naked, noipa)) DumpByte_606de0() {
    asm volatile("lea 4(%%esp),%%ecx\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: "i"(&BinaryChunkWriter::WriteByte) : "memory");
}
void __attribute__((naked, noipa)) DumpHeader_60b830() {
    asm volatile("push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&BinaryChunkWriter::WriteHeader) : "memory");
}
}  // namespace nfs::lua
NFS_BIND_CODE(0x0060e430, nfs::lua::Dump_60e430);
NFS_DIAGNOSTIC_CODE(0x0060e430, nfs::lua::Dump_60e430);
NFS_BIND_CODE(0x00606dc0, nfs::lua::DumpBlock_606dc0);
NFS_DIAGNOSTIC_CODE(0x00606dc0, nfs::lua::DumpBlock_606dc0);
NFS_BIND_CODE(0x00606de0, nfs::lua::DumpByte_606de0);
NFS_DIAGNOSTIC_CODE(0x00606de0, nfs::lua::DumpByte_606de0);
NFS_BIND_CODE(0x0060b830, nfs::lua::DumpHeader_60b830);
NFS_DIAGNOSTIC_CODE(0x0060b830, nfs::lua::DumpHeader_60b830);
NFS_BIND_CODE(0x0060b950, nfs::lua::BinaryChunkWriter::WriteChunk);
NFS_DIAGNOSTIC_CODE(0x0060b950, nfs::lua::BinaryChunkWriter::WriteChunk);
