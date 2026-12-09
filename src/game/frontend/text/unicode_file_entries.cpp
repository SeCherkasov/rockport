#include "game/frontend/text/unicode_file.h"
#include "core/hook.h"

namespace nfs::frontend {
struct UnicodeFileEntries {
    static unsigned __attribute__((noipa, force_align_arg_pointer)) LoadBody(UnicodeFile* file, volatile unsigned* words) {
        return file->LoadArguments(words);
    }
    static unsigned __attribute__((noipa, force_align_arg_pointer)) WrapBody(UnicodeFile* file, const volatile unsigned* words, unsigned short* scan) {
        return file->WrapLines(words, scan);
    }
    static unsigned __attribute__((noipa, force_align_arg_pointer)) SwapBody(UnicodeFile* file, unsigned incomingReply) {
        return file->SwapEndian(incomingReply);
    }
    static unsigned short* NFS_THISCALL __attribute__((noipa, force_align_arg_pointer)) Begin(UnicodeFile* file) {
        return file->Begin();
    }
    static unsigned short* NFS_THISCALL __attribute__((noipa, force_align_arg_pointer)) Next(UnicodeFile* file) {
        return file->Next();
    }
    static unsigned short* NFS_THISCALL __attribute__((noipa, force_align_arg_pointer)) Split(UnicodeFile* file) {
        return file->SplitLines();
    }
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) Swap(UnicodeFile*) {
        asm volatile(
            "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
            "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-12\n\t"
            "movl %%ecx,%%edi\n\tmovl (%%edi),%%esi\n\tcmpl 8(%%edi),%%esi\n\tje 1f\n\t"
            "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
            "call %P0\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
            "1: popl %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
            "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret"
            : : "i"(&SwapBody) : "memory");
    }
};
unsigned NFS_THISCALL UnicodeFile::Load(UnicodeFile*, const char*) {
    asm volatile(
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "movl %%ecx,%%esi\n\tleal 8(%%esp),%%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret $4"
        : : "i"(&UnicodeFileEntries::LoadBody) : "memory");
}
unsigned NFS_THISCALL UnicodeFile::Wrap(UnicodeFile*, int) {
    asm volatile(
        // No native saved home exists until storage/cursor/BOM have been read.
        "movl (%%ecx),%%eax\n\ttestl %%eax,%%eax\n\tje 4f\n\t"
        "movl %%eax,4(%%ecx)\n\tcmpw $0xfeff,(%%eax)\n\tjne 1f\n\t"
        "addl $2,%%eax\n\tmovl %%eax,4(%%ecx)\n\t"
        "1: pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-8\n\t"
        "movl 4(%%ecx),%%edi\n\ttestl %%edi,%%edi\n\tje 3f\n\t"
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-12\n\t"
        "movl $0x20,%%ebp\n\tpushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-16\n\t"
        "leal 16(%%esp),%%eax\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "addl $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "popl %%ebp\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 5\n\t"
        "3: popl %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "4: ret $4"
        : : "i"(&UnicodeFileEntries::WrapBody) : "memory");
}
UnicodeFile* NFS_THISCALL UnicodeFile::Initialize(UnicodeFile*, const char*) {
    asm volatile(
        "movl 4(%%esp),%%eax\n\tpushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "movl %%ecx,%%esi\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl $0,8(%%esi)\n\tcall %P0\n\t.cfi_adjust_cfa_offset -4\n\t"
        "movl %%esi,%%eax\n\tpopl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret $4"
        : : "i"(&UnicodeFile::Load) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00512020, nfs::frontend::UnicodeFileEntries::Begin);
NFS_DIAGNOSTIC_CODE(0x00512020, nfs::frontend::UnicodeFileEntries::Begin);
NFS_BIND_CODE(0x00512040, nfs::frontend::UnicodeFileEntries::Next);
NFS_DIAGNOSTIC_CODE(0x00512040, nfs::frontend::UnicodeFileEntries::Next);
NFS_BIND_CODE(0x005120a0, nfs::frontend::UnicodeFileEntries::Swap);
NFS_DIAGNOSTIC_CODE(0x005120a0, nfs::frontend::UnicodeFileEntries::Swap);
NFS_BIND_CODE(0x005120d0, nfs::frontend::UnicodeFileEntries::Split);
NFS_DIAGNOSTIC_CODE(0x005120d0, nfs::frontend::UnicodeFileEntries::Split);
NFS_BIND_CODE(0x00512100, nfs::frontend::UnicodeFile::Wrap);
NFS_DIAGNOSTIC_CODE(0x00512100, nfs::frontend::UnicodeFile::Wrap);
NFS_BIND_CODE(0x00520110, nfs::frontend::UnicodeFile::Load);
NFS_DIAGNOSTIC_CODE(0x00520110, nfs::frontend::UnicodeFile::Load);
NFS_BIND_CODE(0x00532e70, nfs::frontend::UnicodeFile::Initialize);
NFS_DIAGNOSTIC_CODE(0x00532e70, nfs::frontend::UnicodeFile::Initialize);
