#include "game/memory/byte_memory.h"
#include "core/hook.h"

// The original jump entries have the same argument and result contracts.
NFS_BIND_CODE(0x00401ef0, nfs::memory::Copy);
NFS_DIAGNOSTIC_CODE(0x00401ef0, nfs::memory::Copy);
NFS_BIND_CODE(0x005b0eb0, nfs::memory::Copy);
NFS_DIAGNOSTIC_CODE(0x005b0eb0, nfs::memory::Copy);
NFS_BIND_CODE(0x0045ed50, nfs::memory::MoveBytes);
NFS_DIAGNOSTIC_CODE(0x0045ed50, nfs::memory::MoveBytes);
NFS_BIND_CODE(0x0064a970, nfs::memory::MoveBytes);
NFS_DIAGNOSTIC_CODE(0x0064a970, nfs::memory::MoveBytes);

NFS_BIND_CODE(0x007c4840, nfs::memory::Copy);
NFS_DIAGNOSTIC_CODE(0x007c4840, nfs::memory::Copy);
NFS_BIND_CODE(0x007d6d30, nfs::memory::Copy);
NFS_DIAGNOSTIC_CODE(0x007d6d30, nfs::memory::Copy);
NFS_BIND_CODE(0x007d4aa0, nfs::memory::Fill);
NFS_DIAGNOSTIC_CODE(0x007d4aa0, nfs::memory::Fill);

namespace nfs::memory {
__attribute__((naked, noipa)) int AllBytesEqualEntry(const void*, int, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&AllBytesEqual) : "memory");
}
}  // namespace nfs::memory
NFS_BIND_CODE(0x007c79c0, nfs::memory::AllBytesEqualEntry);
NFS_DIAGNOSTIC_CODE(0x007c79c0, nfs::memory::AllBytesEqualEntry);
