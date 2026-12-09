#include "game/frontend/storage/slot_pool_block.h"
#include "game/memory/scalar_deleting_storage.h"
#include "core/hook.h"

namespace nfs::frontend {
namespace {
FESlotPoolBlock* InitializeIncoming(FESlotPoolBlock* block,
                                  volatile unsigned short* stride) {
    return block->InitializeBorrowed(*stride);
}
}  // namespace

// Native reads the original low WORD only after publishing both poison links.
__attribute__((naked, noipa))
FESlotPoolBlock* NFS_THISCALL FESlotPoolBlock::Initialize(
    FESlotPoolBlock*, unsigned short) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $4" :: "i"(&InitializeIncoming) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b0fc0, nfs::frontend::FESlotPoolBlock::Initialize);
NFS_DIAGNOSTIC_CODE(0x005b0fc0, nfs::frontend::FESlotPoolBlock::Initialize);
NFS_BIND_CODE(0x005b10b0, nfs::frontend::FESlotPoolBlock::Destroy);
NFS_DIAGNOSTIC_CODE(0x005b10b0, nfs::frontend::FESlotPoolBlock::Destroy);
NFS_BIND_CODE(0x005b2a10, nfs::frontend::FESlotPoolBlock::Allocate);
NFS_DIAGNOSTIC_CODE(0x005b2a10, nfs::frontend::FESlotPoolBlock::Allocate);
NFS_BIND_CODE(0x005b2aa0, nfs::frontend::FESlotPoolBlock::Release);
NFS_DIAGNOSTIC_CODE(0x005b2aa0, nfs::frontend::FESlotPoolBlock::Release);

NFS_BIND_CODE(0x005b1090,
    nfs::memory::DeleteOwnedStorage<0x005b1090, &nfs::frontend::FESlotPoolBlock::Destroy>);
NFS_DIAGNOSTIC_CODE(0x005b1090,
    nfs::memory::DeleteOwnedStorage<0x005b1090, &nfs::frontend::FESlotPoolBlock::Destroy>);
