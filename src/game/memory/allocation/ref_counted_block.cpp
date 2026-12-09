#include "game/memory/allocation/ref_counted_block.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/memory/pools/fast_memory.h"
#include "game/memory/runtime_memory.h"

namespace nfs::memory {

void RefCountedBlock::Release() {
    volatile BlockReferenceWord* const references = block;
    const unsigned remaining = *references - 1u;
    *references = remaining;
    if (remaining != 0u) {
        return;
    }
    // The decrement can alias this slot. Release the second read, not the
    // pointer whose reference word was decremented.
    void* const released = block;
    if (released != nullptr) {
        runtime::Release(released);
    }
}

RefCountedBlock* RefCountedBlock::DestroyIncoming(
    const volatile unsigned char* flags) {
    Release();
    // Native tests one byte in the original caller cell after payload release.
    if ((*flags & 1u) != 0u) {
        FastMem::Global().ReturnStorageUnchecked(this, 16u);
    }
    return this;
}

namespace {
extern "C" __attribute__((noipa, force_align_arg_pointer))
void RefCountedBlockReleaseIncoming(RefCountedBlock* self) {
    self->Release();
}
extern "C" __attribute__((noipa, force_align_arg_pointer))
RefCountedBlock* RefCountedBlockDestroyIncoming(
    RefCountedBlock* self, const volatile unsigned char* flags) {
    return self->DestroyIncoming(flags);
}

__attribute__((naked, noipa))
void NFS_THISCALL ReleaseBlockEntry(RefCountedBlock*) {
    asm volatile("pushl %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "addl $4, %%esp\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t"
                 "ret"
                 : : "i"(&RefCountedBlockReleaseIncoming)
                 : "eax", "ecx", "edx", "memory");
}

__attribute__((naked, noipa))
RefCountedBlock* NFS_THISCALL DestroyBlockEntry(RefCountedBlock*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\t"
                 "pushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "addl $8, %%esp\n\t"
                 ".cfi_adjust_cfa_offset -8\n\t"
                 "ret $4"
                 : : "i"(&RefCountedBlockDestroyIncoming)
                 : "eax", "ecx", "edx", "memory");
}
}  // namespace
}  // namespace nfs::memory

NFS_BIND_CODE(0x005d0f80, nfs::memory::ReleaseBlockEntry);
NFS_DIAGNOSTIC_CODE(0x005d0f80, nfs::memory::ReleaseBlockEntry);
NFS_BIND_CODE(0x005d1830, nfs::memory::DestroyBlockEntry);
NFS_DIAGNOSTIC_CODE(0x005d1830, nfs::memory::DestroyBlockEntry);
