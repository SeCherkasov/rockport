#include "game/file/archives/chunk_entry_table.h"

#include "core/hook.h"

namespace nfs::file {
unsigned ChunkEntryTable::LoadEntries(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "lea 4(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&LoadEntriesBorrowed) : "eax", "ecx", "edx", "memory", "cc");
}
unsigned ChunkEntryTable::DispatchRecords(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "lea 4(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&DispatchRecordsBorrowed) : "eax", "ecx", "edx", "memory", "cc");
}
}  // namespace nfs::file
NFS_BIND_CODE(0x005cbbf0, nfs::file::ChunkEntryTable::LoadEntries);
NFS_DIAGNOSTIC_CODE(0x005cbbf0, nfs::file::ChunkEntryTable::LoadEntries);
NFS_BIND_CODE(0x005cbc40, nfs::file::ChunkEntryTable::DispatchRecords);
NFS_DIAGNOSTIC_CODE(0x005cbc40, nfs::file::ChunkEntryTable::DispatchRecords);
