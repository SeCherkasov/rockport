#include "game/file/archives/huffman_encoder.h"
#include "core/original.h"
#include "core/hook.h"
namespace nfs::file {
namespace {
void NFS_REGPARM3 InitializeClasses(unsigned, void* context) { HuffmanEncoder::InitializeClasses(context); }
__attribute__((naked, noipa)) void AnalyzeEncoder() {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : [body] "i"(&HuffmanEncoder::AnalyzeIncoming) : "memory");
}
__attribute__((naked, noipa)) void EncodeBody() {
    asm volatile("pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : [body] "i"(&HuffmanEncoder::EncodeBody) : "memory");
}
__attribute__((naked, noipa)) void WriteEncoderBits() {
    asm volatile("leal 16(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 16(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 16(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 16(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $16,%%esp\n\t.cfi_adjust_cfa_offset -16\n\tret"
        : : [body] "i"(&HuffmanEncoder::WriteBitsIncoming) : "memory");
}
}
}
NFS_BIND_CODE(0x0064eea0, nfs::file::InitializeClasses);
NFS_DIAGNOSTIC_CODE(0x0064eea0, nfs::file::InitializeClasses);
NFS_BIND_CODE(0x0064efd0, nfs::file::AnalyzeEncoder);
NFS_DIAGNOSTIC_CODE(0x0064efd0, nfs::file::AnalyzeEncoder);
NFS_BIND_CODE(0x0064fa00, nfs::file::EncodeBody);
NFS_DIAGNOSTIC_CODE(0x0064fa00, nfs::file::EncodeBody);
NFS_BIND_CODE(0x0064e940, nfs::file::WriteEncoderBits);
NFS_DIAGNOSTIC_CODE(0x0064e940, nfs::file::WriteEncoderBits);
