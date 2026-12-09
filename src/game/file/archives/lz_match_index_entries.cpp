#include "game/file/archives/lz_match_index.h"
#include "core/hook.h"

namespace nfs::file {
__attribute__((naked, noipa)) LzMatchNode* NFS_THISCALL LzMatchIndex::Rebind(
    LzMatchIndex*, const unsigned char*, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
        : : [body] "i"(&LzMatchIndex::RebindIncoming) : "memory");
}
} // namespace nfs::file
NFS_BIND_CODE(0x0064da20, nfs::file::LzMatchIndex::Hash);
NFS_DIAGNOSTIC_CODE(0x0064da20, nfs::file::LzMatchIndex::Hash);
NFS_BIND_CODE(0x0064da50, nfs::file::LzMatchIndex::Rebind);
NFS_DIAGNOSTIC_CODE(0x0064da50, nfs::file::LzMatchIndex::Rebind);
NFS_BIND_CODE(0x0064db10, nfs::file::LzMatchIndex::BucketHead);
NFS_DIAGNOSTIC_CODE(0x0064db10, nfs::file::LzMatchIndex::BucketHead);
