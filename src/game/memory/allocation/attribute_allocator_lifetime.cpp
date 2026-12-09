#include "game/memory/allocation/attribute_allocators.h"

#include "game/memory/pools/fast_memory.h"
#include "core/original.h"
#include "game/race/original_data/objects.h"

namespace nfs::memory {
namespace {
using InterfaceWord = unsigned __attribute__((may_alias));

void RestoreBaseInterface(void* object) {
    *reinterpret_cast<volatile InterfaceWord*>(object) = NFS_AT_INT(rdata_008A397C);
}
}  // namespace

void NFS_THISCALL CountingAllocator::Destroy(CountingAllocator* self) {
    RestoreBaseInterface(self);
}

CountingAllocator* CountingAllocator::DeleteIncoming(
    CountingAllocator* self, const volatile unsigned char* flags) {
    Destroy(self);
    // Native reads the caller's flag BYTE only after publishing the base table.
    if ((*flags & 1u) != 0 && self != nullptr) {
        FastMem::Global().Free(self, sizeof(CountingAllocator), nullptr);
    }
    return self;
}

void NFS_THISCALL LinearAllocator::Destroy(LinearAllocator* self) {
    RestoreBaseInterface(self);
}

LinearAllocator* LinearAllocator::DeleteIncoming(
    LinearAllocator* self, const volatile unsigned char* flags) {
    Destroy(self);
    if ((*flags & 1u) != 0 && self != nullptr) {
        // The backing region remains borrowed; only this allocator is returned.
        FastMem::Global().Free(self, sizeof(LinearAllocator), nullptr);
    }
    return self;
}

// Borrow only the original public flag cell. Compiler-owned worker frames
// perform the lifecycle; no native private stack or saved-register homes are copied.
#define ATTRIBUTE_ALLOCATOR_DELETE(Type) \
Type* NFS_THISCALL Type::Delete(Type*, unsigned) { \
    asm volatile("leal 4(%%esp), %%eax\n\t" \
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t" \
                 "call %c0\n\t" \
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t" \
                 "ret $4" \
                 : : "i"(&Type::DeleteIncoming) : "eax", "ecx", "edx", "memory", "cc"); \
}

ATTRIBUTE_ALLOCATOR_DELETE(CountingAllocator)
ATTRIBUTE_ALLOCATOR_DELETE(LinearAllocator)
#undef ATTRIBUTE_ALLOCATOR_DELETE

}  // namespace nfs::memory
