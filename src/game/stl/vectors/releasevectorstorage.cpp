#include "game/memory/pools/fast_memory.h"
#include "game/runtime/exit_registry.h"
#include "game/message/original_data/objects.h"
#include "core/opaque.h"
#include "game/stl/vectors/releasevectorstorage.h"
#include "game/stl/vectors/spare_ref_nodes.h"

#include <cstring>

#include "core/hook.h"
#include "game/memory/allocation/heap.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {

namespace {

template <class T>
T ReadVectorCell(const void* base, std::size_t offset) {
    T value;
    std::memcpy(&value, static_cast<const unsigned char*>(base) + offset, sizeof(value));
    return value;
}

constexpr auto kFirst = offsetof(FastCountedHandleVector, first);
constexpr auto kLast = offsetof(FastCountedHandleVector, last);
constexpr auto kEnd = offsetof(FastCountedHandleVector, end);

}  // namespace

// 0x5D5F50, 110 bytes. Tidies a vector of counted handles held in the
// FastMem pool: a live buffer (+0x4) has its range released (0x5D5470;
// the allocator byte goes by value from a slot that still holds `self`,
// and so does the fourth word), and the buffer itself goes back to the
// heap (Heap_Free 0x4655F0) when its capacity is over 0x400 bytes, or
// onto the head of the pool's free list for its size class at 0x00925B30
// otherwise. Begin, end and capacity are then cleared. Thiscall, plain
// ret.
void NFS_THISCALL ReleaseFastCountedHandleVectorStorage(void* self) {
    using DestroyFn = void(void*, void*, void*, void*);
    using FreeFn = void(void*);
    if (auto* const first = ReadVectorCell<void*>(self, kFirst); first != nullptr) {
        ::nfs::CodeAt<DestroyFn>(0x005d5470u)(
            first, ReadVectorCell<void*>(self, kLast), self, self);
        auto* const buffer = ReadVectorCell<unsigned*>(self, kFirst);
        if (buffer != nullptr) {
            const unsigned bytes =
                static_cast<unsigned>(
                    (ReadVectorCell<unsigned>(self, kEnd) -
                     reinterpret_cast<unsigned>(buffer)) >> 2)
                << 2;
            if (bytes > 0x400u) {
                ::nfs::Named<FreeFn>(&::nfs::memory::HeapFree)(buffer);
            } else {
                unsigned** const lists =
                    reinterpret_cast<unsigned**>(NFS_AT(fastMemoryPool));
                const unsigned bucket = (bytes - 1) >> 4;
                *reinterpret_cast<unsigned**>(buffer) = lists[bucket];
                lists[bucket] = buffer;
            }
        }
    }
    std::memset(static_cast<unsigned char*>(self) + kFirst, 0,
                sizeof(FastCountedHandleVector) - kFirst);
}


unsigned NFS_THISCALL ReleaseFastEightByteVectorStorageWithReply(void*) {
    // Keep the whole native reply. An empty vector never writes EAX, and
    // clearing the three pointer cells after either release must leave it intact.
    asm volatile(
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "mov %%ecx,%%esi\n\tmov 4(%%esi),%%ecx\n\ttest %%ecx,%%ecx\n\tje 2f\n\t"
        "mov 12(%%esi),%%eax\n\tsub %%ecx,%%eax\n\tsar $3,%%eax\n\tshl $3,%%eax\n\t"
        "cmp $0x400,%%eax\n\tjbe 1f\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[release]\n\t"
        "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tjmp 2f\n\t"
        "1: dec %%eax\n\tshr $4,%%eax\n\tmov %c[heads](,%%eax,4),%%edx\n\t"
        "mov %%edx,(%%ecx)\n\tmov %%ecx,%c[heads](,%%eax,4)\n\t"
        "2: movl $0,4(%%esi)\n\tmovl $0,8(%%esi)\n\tmovl $0,12(%%esi)\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret"
        :: [heads] "i"(NFS_AT(fastMemoryPool)), [release] "i"(&memory::HeapFree)
        : "memory", "cc");
}

namespace {

int RegisterSharedEightByteVectorCleanup() {
    return runtime::ExitRegistry::RegisterAtExit([] {
        ReleaseFastEightByteVectorStorageWithReply(OpaqueAt<void>(NFS_AT(bss_0091DDC0)));
    });
}

int RegisterSharedCountedHandleVectorCleanup() {
    return runtime::ExitRegistry::RegisterAtExit([] {
        ReleaseFastCountedHandleVectorStorage(&SpareRefNodes::Storage());
    });
}

}  // namespace

}  // namespace nfs::stl

NFS_BIND_CODE(0x005d4760, nfs::stl::ReleaseFastEightByteVectorStorageWithReply);
NFS_DIAGNOSTIC_CODE(0x005d4760, nfs::stl::ReleaseFastEightByteVectorStorageWithReply);
NFS_BIND_CODE(0x005d52b0, nfs::stl::ReleaseFastEightByteVectorStorageWithReply);
NFS_DIAGNOSTIC_CODE(0x005d52b0, nfs::stl::ReleaseFastEightByteVectorStorageWithReply);
NFS_BIND_CODE(0x005d5cc0, nfs::stl::ReleaseFastEightByteVectorStorageWithReply);
NFS_DIAGNOSTIC_CODE(0x005d5cc0, nfs::stl::ReleaseFastEightByteVectorStorageWithReply);
NFS_BIND_CODE(0x005d6260, nfs::stl::ReleaseFastEightByteVectorStorageWithReply);
NFS_DIAGNOSTIC_CODE(0x005d6260, nfs::stl::ReleaseFastEightByteVectorStorageWithReply);
NFS_BIND_CODE(0x005d5230, nfs::stl::ReleaseFastEightByteVectorStorageWithReply);
NFS_DIAGNOSTIC_CODE(0x005d5230, nfs::stl::ReleaseFastEightByteVectorStorageWithReply);
NFS_BIND_CODE(0x005d59d0, nfs::stl::ReleaseFastEightByteVectorStorageWithReply);
NFS_DIAGNOSTIC_CODE(0x005d59d0, nfs::stl::ReleaseFastEightByteVectorStorageWithReply);
NFS_BIND_CODE(0x005d59e0, nfs::stl::ReleaseFastEightByteVectorStorageWithReply);
NFS_DIAGNOSTIC_CODE(0x005d59e0, nfs::stl::ReleaseFastEightByteVectorStorageWithReply);
NFS_BIND_CODE(0x005d5cb0, nfs::stl::ReleaseFastEightByteVectorStorageWithReply);
NFS_DIAGNOSTIC_CODE(0x005d5cb0, nfs::stl::ReleaseFastEightByteVectorStorageWithReply);
NFS_BIND_CODE(0x005d5f20, nfs::stl::ReleaseFastEightByteVectorStorageWithReply);
NFS_DIAGNOSTIC_CODE(0x005d5f20, nfs::stl::ReleaseFastEightByteVectorStorageWithReply);
NFS_BIND_CODE(0x005d5f50, nfs::stl::ReleaseFastCountedHandleVectorStorage);
NFS_DIAGNOSTIC_CODE(0x005d5f50, nfs::stl::ReleaseFastCountedHandleVectorStorage);
NFS_BIND_CODE(0x005d64e0, nfs::stl::ReleaseFastCountedHandleVectorStorage);
NFS_DIAGNOSTIC_CODE(0x005d64e0, nfs::stl::ReleaseFastCountedHandleVectorStorage);

NFS_BIND_CODE(0x008867d0, nfs::stl::RegisterSharedEightByteVectorCleanup);
NFS_DIAGNOSTIC_CODE(0x008867d0, nfs::stl::RegisterSharedEightByteVectorCleanup);
NFS_BIND_CODE(0x00886810, nfs::stl::RegisterSharedCountedHandleVectorCleanup);
NFS_DIAGNOSTIC_CODE(0x00886810, nfs::stl::RegisterSharedCountedHandleVectorCleanup);
