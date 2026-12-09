#include "game/world/collision/wcollisionpack.h"
#include "game/memory/pools/fast_memory.h"
#include "core/hook.h"

namespace nfs::world {
namespace {
struct __attribute__((may_alias)) SizeArgument {
    volatile int value;
};
struct __attribute__((may_alias)) DeleteArgument {
    volatile unsigned char flags;
    unsigned char padding[3];
};
static_assert(sizeof(SizeArgument) == 4);
static_assert(sizeof(DeleteArgument) == 4);
}

struct WCollisionPack::StorageLifetime {
    static void ClearForConstruction(WCollisionPack* owner) {
        auto* const fields = static_cast<volatile WCollisionPack*>(owner);
        fields->field_0 = 0;
        fields->field_4 = 0;
        fields->field_8 = nullptr;
        fields->field_c = 0;
        fields->field_10 = nullptr;
    }

    static void ClearForDeletion(WCollisionPack* owner) {
        auto* const fields = static_cast<volatile WCollisionPack*>(owner);
        // This differs from construction: preserve the native reset order.
        fields->field_0 = 0;
        fields->field_8 = nullptr;
        fields->field_10 = nullptr;
        fields->field_4 = 0;
        fields->field_c = 0;
    }

    __attribute__((force_align_arg_pointer))
    static WCollisionPack* ConstructBorrowed(WCollisionPack* owner,
                                            SizeArgument* original) {
        ClearForConstruction(owner);
        // The actual S+4 cell may alias the fields just cleared. Native reads
        // it after those five stores and retains that word across binding.
        const int size = original->value;
        const unsigned rounded = (static_cast<unsigned>(size) + 0x17u) & ~0xfu;
        static_cast<volatile WCollisionPack*>(owner)->field_14 = rounded;
        WCollisionPack::BindLoadedGroup(owner, size);
        return owner;
    }

    __attribute__((force_align_arg_pointer))
    static WCollisionPack* DeleteBorrowed(WCollisionPack* owner,
                                         DeleteArgument* original) {
        // Native samples only the low byte, before any aliased reset store.
        const unsigned char flags = original->flags;
        ClearForDeletion(owner);
        if ((flags & 1u) != 0) {
            memory::FastMem::Global().Free(owner, 0x18u, nullptr);
        }
        return owner;
    }
};

// Borrow the genuine S+4 cell rather than materializing its value on entry.
__attribute__((naked)) WCollisionPack* NFS_THISCALL WCollisionPack::ConstructStorage(
    void*, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : "i"(&StorageLifetime::ConstructBorrowed) : "memory");
}

__attribute__((naked)) WCollisionPack* NFS_THISCALL WCollisionPack::DeleteStorage(
    void*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : "i"(&StorageLifetime::DeleteBorrowed) : "memory");
}
}  // namespace nfs::world

NFS_BIND_CODE(0x00772d70, nfs::world::WCollisionPack::ConstructStorage);
NFS_DIAGNOSTIC_CODE(0x00772d70, nfs::world::WCollisionPack::ConstructStorage);
NFS_BIND_CODE(0x00772cb0, nfs::world::WCollisionPack::DeleteStorage);
NFS_DIAGNOSTIC_CODE(0x00772cb0, nfs::world::WCollisionPack::DeleteStorage);
