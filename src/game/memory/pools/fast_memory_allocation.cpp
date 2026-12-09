#include "game/memory/legacy/memory.h"
#include "core/hook.h"

namespace nfs::memory {

// This boundary retains the allocator's full pointer or NULL reply; it
// adds no retry, accounting, tag or current-allocator selection policy.
__attribute__((noipa, force_align_arg_pointer))
void* FastMem::AllocateBlock(unsigned size) {
    return kFastMem->Allocate(size, nullptr);
}

__attribute__((force_align_arg_pointer))
void* __attribute__((stdcall)) FastMem::BuildPooledRecord(
    unsigned first, unsigned second, unsigned third, void* source, unsigned char flag) {
    void* const block = AllocateBlock(0x30u);
    if (block == nullptr) {
        return nullptr;
    }

    auto* const words = static_cast<unsigned*>(block);
    words[0] = first;
    words[1] = second;
    words[2] = third;

    // Each read follows the previous write, including when the source overlaps the record.
    const auto* const input = static_cast<const unsigned*>(source);
    words[4] = input[0];
    words[5] = input[1];
    words[6] = input[2];
    words[7] = input[3];
    words[8] = input[4];
    words[9] = input[5];

    auto* const bytes = static_cast<unsigned char*>(block);
    bytes[0x28] = flag;
    bytes[0x29] = 0u;
    return block;
}

}  // namespace nfs::memory

using SizedBlockAllocation = void*(unsigned);
static_assert(__is_same(decltype(nfs::memory::FastMem::AllocateBlock), SizedBlockAllocation));

NFS_BIND_CODE(0x0065cfe0, nfs::memory::FastMem::BuildPooledRecord);
NFS_DIAGNOSTIC_CODE(0x0065cfe0, nfs::memory::FastMem::BuildPooledRecord);

NFS_BIND_CODE(0x00467760, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00467760, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x004028a0, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x004028a0, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00402ab0, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00402ab0, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00402af0, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00402af0, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00403d70, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00403d70, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00403de0, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00403de0, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00403e20, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00403e20, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x004044d0, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x004044d0, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00405100, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00405100, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x004051d0, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x004051d0, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x004052b0, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x004052b0, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00405430, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00405430, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x004054d0, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x004054d0, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00409690, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00409690, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x0040a820, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x0040a820, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x0040b460, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x0040b460, nfs::memory::FastMem::AllocateBlock);

NFS_BIND_CODE(0x004677a0, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x004677a0, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00467840, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00467840, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00467880, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00467880, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00467910, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00467910, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00468460, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00468460, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00487420, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00487420, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00487460, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00487460, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x004ae390, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x004ae390, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x004fdac0, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x004fdac0, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x004fdb10, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x004fdb10, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x0050dda0, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x0050dda0, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x005d3240, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x005d3240, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x005da900, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x005da900, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x005da990, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x005da990, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x005db2b0, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x005db2b0, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x005de040, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x005de040, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00620060, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00620060, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00624b20, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00624b20, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00624b60, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00624b60, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00627430, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00627430, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00627740, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00627740, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00627780, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00627780, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00627b30, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00627b30, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00649e70, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00649e70, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00667b10, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00667b10, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00667c60, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00667c60, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00667e30, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00667e30, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00668190, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00668190, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x006689a0, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x006689a0, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00668aa0, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00668aa0, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00668e10, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00668e10, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00669c70, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00669c70, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00669cb0, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00669cb0, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x0066a610, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x0066a610, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x0066ae30, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x0066ae30, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x0066ae80, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x0066ae80, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x0066b460, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x0066b460, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x0068b4f0, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x0068b4f0, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x0068b590, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x0068b590, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x0068d130, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x0068d130, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x006949a0, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x006949a0, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x006e88f0, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x006e88f0, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x006e8a30, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x006e8a30, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x006e8c10, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x006e8c10, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x006e97f0, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x006e97f0, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x006e9b80, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x006e9b80, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x006e9bc0, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x006e9bc0, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x006ea210, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x006ea210, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00733e30, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00733e30, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00733e90, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00733e90, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x007365a0, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x007365a0, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00736ad0, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00736ad0, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00736cb0, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00736cb0, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00738bd0, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00738bd0, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00762a60, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00762a60, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00762b50, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00762b50, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00762f20, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00762f20, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00763570, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00763570, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x007635d0, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x007635d0, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00763810, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00763810, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00764b90, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00764b90, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x007667d0, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x007667d0, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x00768760, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x00768760, nfs::memory::FastMem::AllocateBlock);
NFS_BIND_CODE(0x007687a0, nfs::memory::FastMem::AllocateBlock);
NFS_DIAGNOSTIC_CODE(0x007687a0, nfs::memory::FastMem::AllocateBlock);
