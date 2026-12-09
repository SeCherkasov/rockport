#include "game/memory/runtime_memory.h"
#include "game/script/speedscript.h"

#include <climits>
#include <cstdlib>

#include "core/fill.h"
#include "core/hook.h"

namespace nfs::script {
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
}  // namespace

void SpeedScript::ReserveEntriesBorrowed(void* self,
                                        const volatile unsigned* incomingCount) {
    const unsigned count = *incomingCount;
    const int used = At<int>(self, 0x154);
    if (count > UINT_MAX / 12u || used < 0 ||
        static_cast<unsigned>(used) > count) {
        std::abort();
    }
    void* const table =
        ::nfs::memory::runtime::Allocate(count * 12u);
    if (table == nullptr && count != 0u) {
        std::abort();
    }
    void* const old = At<void*>(self, 0x15c);
    if (old != nullptr) {
        // Preserve the post-allocation count read at 461B65: allocator
        // callbacks may have changed it since the initial validation.
        asm volatile("" ::: "memory");
        const int copy_count = At<int>(self, 0x154);
        if (copy_count < 0 || static_cast<unsigned>(copy_count) > count) {
            std::abort();
        }
        ::nfs::CopyBlock(table, old, static_cast<unsigned>(copy_count) * 12u);
        ::nfs::memory::runtime::Release(
            At<void*>(self, 0x15c));
    }
    if (old != nullptr) {
        // 461B8D rereads the actual incoming S4 after free, before publication.
        const unsigned publishedCount = *incomingCount;
        At<void*>(self, 0x15c) = table;
        At<unsigned>(self, 0x158) = publishedCount;
    } else {
        At<unsigned>(self, 0x158) = count;
        At<void*>(self, 0x15c) = table;
    }
}

// Borrow the caller's actual count word: the non-null path reloads it after free.
void NFS_THISCALL SpeedScript::ReserveEntries(void*, unsigned) {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $4"
        : : "i"(&SpeedScript::ReserveEntriesBorrowed) : "memory");
}
}  // namespace nfs::script

NFS_BIND_CODE(0x00461b40, nfs::script::SpeedScript::ReserveEntries);
NFS_DIAGNOSTIC_CODE(0x00461b40, nfs::script::SpeedScript::ReserveEntries);
