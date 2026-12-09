#include "game/memory/legacy/memory.h"
#include "core/hook.h"

namespace nfs::memory {

// Native467780..46779A gates the block before reading the second word.
// The member Free remains the canonical sized global-pool operation;
// null tolerance belongs to this runtime-storage boundary, not PoolFree.
namespace {
// This view borrows the physical cdecl homes; the null path must never read S8.
struct __attribute__((may_alias)) SizedReleaseArguments {
    void* block;
    unsigned size;
};
static_assert(sizeof(SizedReleaseArguments) == 8);
static_assert(__builtin_offsetof(SizedReleaseArguments, size) == 4);

__attribute__((noipa, force_align_arg_pointer))
void ReleaseBorrowedArguments(const volatile SizedReleaseArguments* arguments) {
    void* block = arguments->block;
    if (block != nullptr) {
        const unsigned size = arguments->size;
        kFastMem->Free(block, size, nullptr);
    }
}
}  // namespace

__attribute__((naked, noipa))
void FastMem::ReleaseBlock(void*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\t"
                 "pushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "addl $4, %%esp\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t"
                 "ret"
                 : : "i"(&ReleaseBorrowedArguments) : "eax", "ecx", "edx", "memory");
}

}  // namespace nfs::memory

using SizedBlockRelease = void(void*, unsigned);
static_assert(__is_same(decltype(nfs::memory::FastMem::ReleaseBlock), SizedBlockRelease));

NFS_BIND_CODE(0x00467780, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x00467780, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x004028c0, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x004028c0, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x00402ad0, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x00402ad0, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x00402b10, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x00402b10, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x00403d90, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x00403d90, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x00403e00, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x00403e00, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x004044f0, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x004044f0, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x00405120, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x00405120, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x004051f0, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x004051f0, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x004052d0, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x004052d0, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x00405450, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x00405450, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x004054f0, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x004054f0, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x004096b0, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x004096b0, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x0040a840, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x0040a840, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x0040b480, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x0040b480, nfs::memory::FastMem::ReleaseBlock);

NFS_BIND_CODE(0x00467860, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x00467860, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x00468480, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x00468480, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x00487440, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x00487440, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x00487480, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x00487480, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x004ae3b0, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x004ae3b0, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x004fa8e0, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x004fa8e0, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x004fdae0, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x004fdae0, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x004fdb30, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x004fdb30, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x005674b0, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x005674b0, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x005da9b0, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x005da9b0, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x005de060, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x005de060, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x00620080, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x00620080, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x00624b40, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x00624b40, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x00624b80, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x00624b80, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x00627450, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x00627450, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x00627760, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x00627760, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x006277a0, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x006277a0, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x00627b50, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x00627b50, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x00649e50, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x00649e50, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x00667b30, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x00667b30, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x00667c80, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x00667c80, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x00667e50, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x00667e50, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x006681b0, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x006681b0, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x006689c0, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x006689c0, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x00668ac0, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x00668ac0, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x00668e30, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x00668e30, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x00669c90, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x00669c90, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x00669cd0, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x00669cd0, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x0066a630, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x0066a630, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x0066ae50, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x0066ae50, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x0066aea0, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x0066aea0, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x0066b480, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x0066b480, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x0068b510, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x0068b510, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x0068b5b0, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x0068b5b0, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x0068d150, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x0068d150, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x006949c0, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x006949c0, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x006e8910, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x006e8910, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x006e8a50, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x006e8a50, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x006e8c30, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x006e8c30, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x006e9810, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x006e9810, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x006e9ba0, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x006e9ba0, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x006e9be0, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x006e9be0, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x006ea230, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x006ea230, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x00733e50, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x00733e50, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x00733e70, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x00733e70, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x00736af0, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x00736af0, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x00736cd0, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x00736cd0, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x00738bf0, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x00738bf0, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x00762a80, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x00762a80, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x00762b70, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x00762b70, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x00762f40, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x00762f40, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x00763590, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x00763590, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x007635f0, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x007635f0, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x007637f0, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x007637f0, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x00764bb0, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x00764bb0, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x007667f0, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x007667f0, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x00768780, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x00768780, nfs::memory::FastMem::ReleaseBlock);
NFS_BIND_CODE(0x007687c0, nfs::memory::FastMem::ReleaseBlock);
NFS_DIAGNOSTIC_CODE(0x007687c0, nfs::memory::FastMem::ReleaseBlock);
