#include "game/lua/input/binary_chunk_reader.h"
#include "core/hook.h"
#include "core/preserve.h"
namespace nfs::lua {
// Native 614240 borrows its only input from EBX and returns with no words popped.
int __attribute__((naked, noipa)) ReadByte_614240() {
    asm volatile("push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[read]\n\tadd $4,%%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\tret"
        : : [read] "i"(&BinaryChunkReader::ReadByte) : "memory");
}
// EAX=size, ECX=destination, ESI=load; none are stack formals.
void __attribute__((naked, noipa)) LoadBlock_6142c0() {
    asm volatile("push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\tadd $12,%%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\tret"
        :: "i"(&BinaryChunkReader::ReadExact) : "memory");
}
unsigned NFS_REGPARM3 LoadBlock_6142f0(unsigned bytes, void* load, void* destination) {
    return BinaryChunkReader::ReadBlock(static_cast<BinaryChunkLoadState*>(load), destination, bytes);
}
unsigned VectorBody(void* load, void* destination, unsigned count, unsigned size) {
    return BinaryChunkReader::ReadVector(static_cast<BinaryChunkLoadState*>(load), destination, count, size);
}
NFS_TAKES_EDX_ECX_EAX_EDI_CDECL unsigned __attribute__((naked)) LoadVector_614340() {
    asm volatile("push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov %0,%%eax\n\tcall *%%eax\n\tlea 16(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -16\n\tret" :: "i"(&VectorBody) : "memory");
    __builtin_unreachable();
}
int IntegerBody(void* load) { return BinaryChunkReader::ReadInteger(static_cast<BinaryChunkLoadState*>(load)); }
unsigned SizeBody(void* load) { return BinaryChunkReader::ReadSize(static_cast<BinaryChunkLoadState*>(load)); }
long double NumberBody(void* load) { return BinaryChunkReader::ReadNumber(static_cast<BinaryChunkLoadState*>(load)); }
NFS_TAKES_EAX_CDECL int __attribute__((naked)) LoadInt_6143d0() {
    asm volatile("push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov %0,%%eax\n\tcall *%%eax\n\tlea 4(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\tret" :: "i"(&IntegerBody) : "memory");
    __builtin_unreachable();
}
NFS_TAKES_EAX_CDECL unsigned __attribute__((naked)) LoadWord_614450() {
    asm volatile("push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov %0,%%eax\n\tcall *%%eax\n\tlea 4(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\tret" :: "i"(&SizeBody) : "memory");
    __builtin_unreachable();
}
NFS_TAKES_EAX_CDECL long double __attribute__((naked)) LoadFloat_6144b0() {
    asm volatile("push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov %0,%%eax\n\tcall *%%eax\n\tlea 4(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\tret" :: "i"(&NumberBody) : "memory");
    __builtin_unreachable();
}
}
NFS_BIND_CODE(0x006142f0, nfs::lua::LoadBlock_6142f0);
NFS_DIAGNOSTIC_CODE(0x006142f0, nfs::lua::LoadBlock_6142f0);
NFS_BIND_CODE(0x00614340, nfs::lua::LoadVector_614340);
NFS_DIAGNOSTIC_CODE(0x00614340, nfs::lua::LoadVector_614340);
NFS_BIND_CODE(0x006143d0, nfs::lua::LoadInt_6143d0);
NFS_DIAGNOSTIC_CODE(0x006143d0, nfs::lua::LoadInt_6143d0);
NFS_BIND_CODE(0x00614450, nfs::lua::LoadWord_614450);
NFS_DIAGNOSTIC_CODE(0x00614450, nfs::lua::LoadWord_614450);
NFS_BIND_CODE(0x006144b0, nfs::lua::LoadFloat_6144b0);
NFS_DIAGNOSTIC_CODE(0x006144b0, nfs::lua::LoadFloat_6144b0);

NFS_BIND_CODE(0x006142c0, nfs::lua::LoadBlock_6142c0);
NFS_DIAGNOSTIC_CODE(0x006142c0, nfs::lua::LoadBlock_6142c0);

NFS_BIND_CODE(0x00614240, nfs::lua::ReadByte_614240);
NFS_DIAGNOSTIC_CODE(0x00614240, nfs::lua::ReadByte_614240);
