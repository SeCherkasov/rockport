#include "game/lua/memory/block_allocator.h"
#include "core/hook.h"

namespace nfs::lua {

// 0x00613970: retain the original five-word packet for the canonical owner.
void* __attribute__((naked, noipa)) Reallocate_613970(
    void*, void*, unsigned, unsigned, int) {
    asm volatile("jmp %P0" :: "i"(&BlockAllocator::Resize) : "memory");
}

// Native613A00 receives only EAX; the public stack remains cdecl/RET0.
void* __attribute__((naked, noipa)) NewProtoBlock_613a00() {
    asm volatile("push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t"
                 ".cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&BlockAllocator::AllocatePrototypeBlock) : "memory");
}

}  // namespace nfs::lua

NFS_BIND_CODE(0x00613970, nfs::lua::Reallocate_613970);
NFS_DIAGNOSTIC_CODE(0x00613970, nfs::lua::Reallocate_613970);

NFS_BIND_CODE(0x00613a00, nfs::lua::NewProtoBlock_613a00);
NFS_DIAGNOSTIC_CODE(0x00613a00, nfs::lua::NewProtoBlock_613a00);
