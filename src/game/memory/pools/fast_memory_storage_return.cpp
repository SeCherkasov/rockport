#include "game/memory/pools/fast_memory.h"

#include "core/hook.h"
#include "game/memory/heap/general_heap.h"

namespace nfs::memory {
namespace {
typedef void* StoragePointer __attribute__((may_alias));
struct __attribute__((may_alias)) StorageReturnArguments {
    void* block;
    unsigned extent;
};
static_assert(sizeof(StorageReturnArguments) == 8);
static_assert(offsetof(StorageReturnArguments, extent) == 4);

// Borrow the physical cells until the null gate has selected the live extent.
template <unsigned Width>
__attribute__((noipa, force_align_arg_pointer))
void ReturnStorageArguments(const volatile StorageReturnArguments* arguments) {
    void* const block = arguments->block;
    if (block != nullptr) {
        const unsigned extent = arguments->extent;
        FastMem::Global().ReturnStorageUnchecked(block, extent * Width);
    }
}
}  // namespace

void FastMem::ReturnStorageUnchecked(void* block, unsigned bytes) {
    if (bytes > kSmallLimit) {
        GeneralHeap::Free(block);
        return;
    }
    // Integer addressing retains native wrap for bytes==0 as well as for
    // the head address. Storage can alias the selected list cell.
    const unsigned index = (bytes - 1u) >> 4;
    const unsigned address = reinterpret_cast<unsigned>(this) + index * 4u;
    auto* const head = reinterpret_cast<volatile StoragePointer*>(address);
    void* const previous = *head;
    *static_cast<volatile StoragePointer*>(block) = previous;
    *head = block;
}

#define STORAGE_RETURN_ENTRY(Name, Convention, Width, ReturnInstruction)       \
    __attribute__((naked, noipa))                                              \
    void Convention FastMem::Name(void*, unsigned) {                           \
        asm volatile("leal 4(%%esp), %%eax\n\t"                                \
                     "pushl %%eax\n\t"                                         \
                     ".cfi_adjust_cfa_offset 4\n\t"                              \
                     "call %P0\n\t"                                            \
                     "addl $4, %%esp\n\t"                                       \
                     ".cfi_adjust_cfa_offset -4\n\t"                             \
                     ReturnInstruction                                        \
                     : : "i"(&ReturnStorageArguments<Width>)                   \
                     : "eax", "ecx", "edx", "memory");                         \
    }

STORAGE_RETURN_ENTRY(RecycleBlock, , 1, "ret")
STORAGE_RETURN_ENTRY(RecyclePairArray, __attribute__((stdcall)), 8, "ret $8")
STORAGE_RETURN_ENTRY(RecycleSixWordArray, __attribute__((stdcall)), 24, "ret $8")
STORAGE_RETURN_ENTRY(RecycleDwordArray, __attribute__((stdcall)), 4, "ret $8")
#undef STORAGE_RETURN_ENTRY

}  // namespace nfs::memory

NFS_BIND_CODE(0x005d0f40, nfs::memory::FastMem::RecycleBlock);
NFS_DIAGNOSTIC_CODE(0x005d0f40, nfs::memory::FastMem::RecycleBlock);
NFS_BIND_CODE(0x005d0fd0, nfs::memory::FastMem::RecycleBlock);
NFS_DIAGNOSTIC_CODE(0x005d0fd0, nfs::memory::FastMem::RecycleBlock);
NFS_BIND_CODE(0x005d1120, nfs::memory::FastMem::RecyclePairArray);
NFS_DIAGNOSTIC_CODE(0x005d1120, nfs::memory::FastMem::RecyclePairArray);
NFS_BIND_CODE(0x005d1200, nfs::memory::FastMem::RecyclePairArray);
NFS_DIAGNOSTIC_CODE(0x005d1200, nfs::memory::FastMem::RecyclePairArray);
NFS_BIND_CODE(0x005d13a0, nfs::memory::FastMem::RecyclePairArray);
NFS_DIAGNOSTIC_CODE(0x005d13a0, nfs::memory::FastMem::RecyclePairArray);
NFS_BIND_CODE(0x005d1160, nfs::memory::FastMem::RecycleSixWordArray);
NFS_DIAGNOSTIC_CODE(0x005d1160, nfs::memory::FastMem::RecycleSixWordArray);
NFS_BIND_CODE(0x005d1290, nfs::memory::FastMem::RecycleDwordArray);
NFS_DIAGNOSTIC_CODE(0x005d1290, nfs::memory::FastMem::RecycleDwordArray);
