#include "game/memory/pools/fast_memory.h"
#include "game/stl/original_data/low_rdata.h"
#include "core/original_data/shared/objects.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

namespace nfs::memory {
namespace {
struct __attribute__((may_alias)) ArrayAllocationRequest {
    unsigned countOrBytes;
    const char* tag;
};
struct __attribute__((may_alias)) ArrayReleaseRequest {
    void* block;
    unsigned count;
};
static_assert(sizeof(ArrayAllocationRequest) == 8);
static_assert(offsetof(ArrayAllocationRequest, tag) == 4);
static_assert(sizeof(ArrayReleaseRequest) == 8);
static_assert(offsetof(ArrayReleaseRequest, count) == 4);

bool PrepareArrayStorage(volatile ArrayAllocationRequest* request,
                         unsigned recordBytes) {
    const unsigned count = request->countOrBytes;
    if (count == 0) return false;
    // Native allocation replaces S8 before publishing the scaled S4 word.
    request->tag = nullptr;
    request->countOrBytes = count * recordBytes;
    return true;
}

template <bool Tagged>
void ReleaseArrayStorageArguments(const volatile ArrayReleaseRequest* request,
                                  unsigned recordBytes) {
    void* const block = request->block;
    if (block != nullptr) {
        const unsigned count = request->count;
        if constexpr (Tagged) {
            FastMem::Global().Free(block, count * recordBytes,
                reinterpret_cast<const char*>(NFS_AT(stlPoolTag)));
        } else {
            FastMem::Global().Free(block, count * recordBytes, nullptr);
        }
    }
}
}  // namespace

void* FastMem::AllocateArrayStorage(unsigned count, unsigned recordBytes) {
    ArrayAllocationRequest request{count, nullptr};
    if (!PrepareArrayStorage(&request, recordBytes)) return nullptr;
    return Global().Allocate(request.countOrBytes, request.tag);
}

void FastMem::ReleaseArrayStorage(void* block, unsigned count,
                                  unsigned recordBytes) {
    const ArrayReleaseRequest request{block, count};
    ReleaseArrayStorageArguments<false>(&request, recordBytes);
}

void FastMem::ReleaseNonNullTaggedArrayStorage(void* block, unsigned count,
                                              unsigned recordBytes) {
    Global().Free(block, count * recordBytes,
                  reinterpret_cast<const char*>(NFS_AT(stlPoolTag)));
}

// The native allocator hands its actual two rewritten argument cells to the
// existing pool ingress. Typed C++ clients instead use FastMem::ArrayStorage.
template <unsigned Identity, unsigned RecordBytes>
struct FastMemArrayEntries {
    static constexpr bool kTaggedRelease =
        Identity == 0x0040c730u || Identity == 0x006cc340u;

    __attribute__((naked, noipa, no_icf))
    static void* NFS_STDCALL Allocate(unsigned, unsigned) {
        asm volatile(
            "pushl %%ebp\n\t"
            ".cfi_adjust_cfa_offset 4\n\t"
            ".cfi_offset 5,-8\n\t"
            "movl %%esp,%%ebp\n\t"
            ".cfi_def_cfa_register 5\n\t"
            "andl $-16,%%esp\n\t"
            "subl $8,%%esp\n\t"
            "leal 8(%%ebp),%%eax\n\t"
            "pushl %0\n\t"
            "pushl %%eax\n\t"
            "call %P1\n\t"
            "movl %%ebp,%%esp\n\t"
            "popl %%ebp\n\t"
            ".cfi_def_cfa 4,4\n\t"
            ".cfi_restore 5\n\t"
            "testb %%al,%%al\n\t"
            "jz 1f\n\t"
            "movl $" NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) ",%%ecx\n\t"
            "jmp %P2\n"
            "1:\n\t"
            "xorl %%eax,%%eax\n\t"
            "ret $8"
            :: "i"(RecordBytes), "i"(&PrepareArrayStorage),
               "i"(&FastMemAlloc));
    }

    __attribute__((naked, noipa, no_icf))
    static void NFS_STDCALL Release(void*, unsigned) {
        asm volatile(
            "pushl %%ebp\n\t"
            ".cfi_adjust_cfa_offset 4\n\t"
            ".cfi_offset 5,-8\n\t"
            "movl %%esp,%%ebp\n\t"
            ".cfi_def_cfa_register 5\n\t"
            "andl $-16,%%esp\n\t"
            "subl $8,%%esp\n\t"
            "leal 8(%%ebp),%%eax\n\t"
            "pushl %0\n\t"
            "pushl %%eax\n\t"
            "call %P1\n\t"
            "movl %%ebp,%%esp\n\t"
            "popl %%ebp\n\t"
            ".cfi_def_cfa 4,4\n\t"
            ".cfi_restore 5\n\t"
            "ret $8"
            :: "i"(RecordBytes), "i"(&ReleaseArrayStorageArguments<kTaggedRelease>));
    }
};
}  // namespace nfs::memory

// Counted releases formerly spread across the vector allocator shapes.
NFS_BIND_CODE(0x0040bf40, nfs::memory::FastMemArrayEntries<0x0040bf40u, 8u>::Release);
NFS_DIAGNOSTIC_CODE(0x0040bf40, nfs::memory::FastMemArrayEntries<0x0040bf40u, 8u>::Release);
NFS_BIND_CODE(0x0040c160, nfs::memory::FastMemArrayEntries<0x0040bf40u, 8u>::Release);
NFS_DIAGNOSTIC_CODE(0x0040c160, nfs::memory::FastMemArrayEntries<0x0040bf40u, 8u>::Release);
NFS_BIND_CODE(0x004b6d90, nfs::memory::FastMemArrayEntries<0x0040bf40u, 8u>::Release);
NFS_DIAGNOSTIC_CODE(0x004b6d90, nfs::memory::FastMemArrayEntries<0x0040bf40u, 8u>::Release);
NFS_BIND_CODE(0x005000a0, nfs::memory::FastMemArrayEntries<0x0040bf40u, 8u>::Release);
NFS_DIAGNOSTIC_CODE(0x005000a0, nfs::memory::FastMemArrayEntries<0x0040bf40u, 8u>::Release);
NFS_BIND_CODE(0x0066d940, nfs::memory::FastMemArrayEntries<0x0040bf40u, 8u>::Release);
NFS_DIAGNOSTIC_CODE(0x0066d940, nfs::memory::FastMemArrayEntries<0x0040bf40u, 8u>::Release);
NFS_BIND_CODE(0x0040d640, nfs::memory::FastMemArrayEntries<0x0040d640u, 32u>::Release);
NFS_DIAGNOSTIC_CODE(0x0040d640, nfs::memory::FastMemArrayEntries<0x0040d640u, 32u>::Release);
NFS_BIND_CODE(0x005df9c0, nfs::memory::FastMemArrayEntries<0x0040d640u, 32u>::Release);
NFS_DIAGNOSTIC_CODE(0x005df9c0, nfs::memory::FastMemArrayEntries<0x0040d640u, 32u>::Release);
NFS_BIND_CODE(0x0040cac0, nfs::memory::FastMemArrayEntries<0x0040cac0u, 28u>::Release);
NFS_DIAGNOSTIC_CODE(0x0040cac0, nfs::memory::FastMemArrayEntries<0x0040cac0u, 28u>::Release);
NFS_BIND_CODE(0x00655000, nfs::memory::FastMemArrayEntries<0x00655000u, 36u>::Release);
NFS_DIAGNOSTIC_CODE(0x00655000, nfs::memory::FastMemArrayEntries<0x00655000u, 36u>::Release);
NFS_BIND_CODE(0x005df7b0, nfs::memory::FastMemArrayEntries<0x00655000u, 36u>::Release);
NFS_DIAGNOSTIC_CODE(0x005df7b0, nfs::memory::FastMemArrayEntries<0x00655000u, 36u>::Release);
NFS_BIND_CODE(0x00608fa0, nfs::memory::FastMemArrayEntries<0x00655000u, 36u>::Release);
NFS_DIAGNOSTIC_CODE(0x00608fa0, nfs::memory::FastMemArrayEntries<0x00655000u, 36u>::Release);
NFS_BIND_CODE(0x00702960, nfs::memory::FastMemArrayEntries<0x00702960u, 44u>::Release);
NFS_DIAGNOSTIC_CODE(0x00702960, nfs::memory::FastMemArrayEntries<0x00702960u, 44u>::Release);
NFS_BIND_CODE(0x006eb1c0, nfs::memory::FastMemArrayEntries<0x006eb1c0u, 16u>::Release);
NFS_DIAGNOSTIC_CODE(0x006eb1c0, nfs::memory::FastMemArrayEntries<0x006eb1c0u, 16u>::Release);
NFS_BIND_CODE(0x006cc340, nfs::memory::FastMemArrayEntries<0x006cc340u, 8u>::Release);
NFS_DIAGNOSTIC_CODE(0x006cc340, nfs::memory::FastMemArrayEntries<0x006cc340u, 8u>::Release);
NFS_BIND_CODE(0x0040c730, nfs::memory::FastMemArrayEntries<0x0040c730u, 32u>::Release);
NFS_DIAGNOSTIC_CODE(0x0040c730, nfs::memory::FastMemArrayEntries<0x0040c730u, 32u>::Release);

NFS_BIND_CODE(0x004b7090, nfs::memory::FastMemArrayEntries<0x004b7090u, 48u>::Release);
NFS_DIAGNOSTIC_CODE(0x004b7090, nfs::memory::FastMemArrayEntries<0x004b7090u, 48u>::Release);
NFS_BIND_CODE(0x005001f0, nfs::memory::FastMemArrayEntries<0x005001f0u, 24u>::Release);
NFS_DIAGNOSTIC_CODE(0x005001f0, nfs::memory::FastMemArrayEntries<0x005001f0u, 24u>::Release);
NFS_BIND_CODE(0x005002d0, nfs::memory::FastMemArrayEntries<0x005002d0u, 24u>::Release);
NFS_DIAGNOSTIC_CODE(0x005002d0, nfs::memory::FastMemArrayEntries<0x005002d0u, 24u>::Release);
NFS_BIND_CODE(0x005dec40, nfs::memory::FastMemArrayEntries<0x005dec40u, 24u>::Release);
NFS_DIAGNOSTIC_CODE(0x005dec40, nfs::memory::FastMemArrayEntries<0x005dec40u, 24u>::Release);
NFS_BIND_CODE(0x005dee20, nfs::memory::FastMemArrayEntries<0x005dee20u, 24u>::Release);
NFS_DIAGNOSTIC_CODE(0x005dee20, nfs::memory::FastMemArrayEntries<0x005dee20u, 24u>::Release);
NFS_BIND_CODE(0x006089b0, nfs::memory::FastMemArrayEntries<0x006089b0u, 24u>::Release);
NFS_DIAGNOSTIC_CODE(0x006089b0, nfs::memory::FastMemArrayEntries<0x006089b0u, 24u>::Release);
NFS_BIND_CODE(0x006551a0, nfs::memory::FastMemArrayEntries<0x006551a0u, 48u>::Release);
NFS_DIAGNOSTIC_CODE(0x006551a0, nfs::memory::FastMemArrayEntries<0x006551a0u, 48u>::Release);
NFS_BIND_CODE(0x0066d640, nfs::memory::FastMemArrayEntries<0x0066d640u, 24u>::Release);
NFS_DIAGNOSTIC_CODE(0x0066d640, nfs::memory::FastMemArrayEntries<0x0066d640u, 24u>::Release);
NFS_BIND_CODE(0x0066dea0, nfs::memory::FastMemArrayEntries<0x0066dea0u, 24u>::Release);
NFS_DIAGNOSTIC_CODE(0x0066dea0, nfs::memory::FastMemArrayEntries<0x0066dea0u, 24u>::Release);
NFS_BIND_CODE(0x0066e070, nfs::memory::FastMemArrayEntries<0x0066e070u, 24u>::Release);
NFS_DIAGNOSTIC_CODE(0x0066e070, nfs::memory::FastMemArrayEntries<0x0066e070u, 24u>::Release);
NFS_BIND_CODE(0x00695210, nfs::memory::FastMemArrayEntries<0x00695210u, 24u>::Release);
NFS_DIAGNOSTIC_CODE(0x00695210, nfs::memory::FastMemArrayEntries<0x00695210u, 24u>::Release);
NFS_BIND_CODE(0x006eb3b0, nfs::memory::FastMemArrayEntries<0x006eb3b0u, 24u>::Release);
NFS_DIAGNOSTIC_CODE(0x006eb3b0, nfs::memory::FastMemArrayEntries<0x006eb3b0u, 24u>::Release);
NFS_BIND_CODE(0x00702800, nfs::memory::FastMemArrayEntries<0x00702800u, 24u>::Release);
NFS_DIAGNOSTIC_CODE(0x00702800, nfs::memory::FastMemArrayEntries<0x00702800u, 24u>::Release);
NFS_BIND_CODE(0x007261f0, nfs::memory::FastMemArrayEntries<0x007261f0u, 24u>::Release);
NFS_DIAGNOSTIC_CODE(0x007261f0, nfs::memory::FastMemArrayEntries<0x007261f0u, 24u>::Release);
NFS_BIND_CODE(0x0073f7f0, nfs::memory::FastMemArrayEntries<0x0073f7f0u, 24u>::Release);
NFS_DIAGNOSTIC_CODE(0x0073f7f0, nfs::memory::FastMemArrayEntries<0x0073f7f0u, 24u>::Release);
NFS_BIND_CODE(0x00769db0, nfs::memory::FastMemArrayEntries<0x00769db0u, 48u>::Release);
NFS_DIAGNOSTIC_CODE(0x00769db0, nfs::memory::FastMemArrayEntries<0x00769db0u, 48u>::Release);
NFS_BIND_CODE(0x0076a0b0, nfs::memory::FastMemArrayEntries<0x0076a0b0u, 24u>::Release);
NFS_DIAGNOSTIC_CODE(0x0076a0b0, nfs::memory::FastMemArrayEntries<0x0076a0b0u, 24u>::Release);
NFS_BIND_CODE(0x0076a810, nfs::memory::FastMemArrayEntries<0x0076a810u, 24u>::Release);
NFS_DIAGNOSTIC_CODE(0x0076a810, nfs::memory::FastMemArrayEntries<0x0076a810u, 24u>::Release);
NFS_BIND_CODE(0x0076ab70, nfs::memory::FastMemArrayEntries<0x0076ab70u, 24u>::Release);
NFS_DIAGNOSTIC_CODE(0x0076ab70, nfs::memory::FastMemArrayEntries<0x0076ab70u, 24u>::Release);
NFS_BIND_CODE(0x0076ac40, nfs::memory::FastMemArrayEntries<0x0076ac40u, 24u>::Release);
NFS_DIAGNOSTIC_CODE(0x0076ac40, nfs::memory::FastMemArrayEntries<0x0076ac40u, 24u>::Release);
NFS_BIND_CODE(0x0078f6a0, nfs::memory::FastMemArrayEntries<0x0078f6a0u, 24u>::Release);
NFS_DIAGNOSTIC_CODE(0x0078f6a0, nfs::memory::FastMemArrayEntries<0x0078f6a0u, 24u>::Release);
NFS_BIND_CODE(0x004b6d60, nfs::memory::FastMemArrayEntries<0x004b6d60u, 8u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x004b6d60, nfs::memory::FastMemArrayEntries<0x004b6d60u, 8u>::Allocate);
NFS_BIND_CODE(0x004b6e20, nfs::memory::FastMemArrayEntries<0x004b6e20u, 4u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x004b6e20, nfs::memory::FastMemArrayEntries<0x004b6e20u, 4u>::Allocate);
NFS_BIND_CODE(0x004b6ec0, nfs::memory::FastMemArrayEntries<0x004b6ec0u, 4u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x004b6ec0, nfs::memory::FastMemArrayEntries<0x004b6ec0u, 4u>::Allocate);
NFS_BIND_CODE(0x004b73b0, nfs::memory::FastMemArrayEntries<0x004b73b0u, 4u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x004b73b0, nfs::memory::FastMemArrayEntries<0x004b73b0u, 4u>::Allocate);
NFS_BIND_CODE(0x004b7680, nfs::memory::FastMemArrayEntries<0x004b7680u, 16u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x004b7680, nfs::memory::FastMemArrayEntries<0x004b7680u, 16u>::Allocate);
NFS_BIND_CODE(0x004e48b0, nfs::memory::FastMemArrayEntries<0x004e48b0u, 4u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x004e48b0, nfs::memory::FastMemArrayEntries<0x004e48b0u, 4u>::Allocate);
NFS_BIND_CODE(0x00500070, nfs::memory::FastMemArrayEntries<0x00500070u, 8u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x00500070, nfs::memory::FastMemArrayEntries<0x00500070u, 8u>::Allocate);
NFS_BIND_CODE(0x005d3370, nfs::memory::FastMemArrayEntries<0x005d3370u, 8u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x005d3370, nfs::memory::FastMemArrayEntries<0x005d3370u, 8u>::Allocate);
NFS_BIND_CODE(0x005dea90, nfs::memory::FastMemArrayEntries<0x005dea90u, 4u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x005dea90, nfs::memory::FastMemArrayEntries<0x005dea90u, 4u>::Allocate);
NFS_BIND_CODE(0x005def70, nfs::memory::FastMemArrayEntries<0x005def70u, 4u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x005def70, nfs::memory::FastMemArrayEntries<0x005def70u, 4u>::Allocate);
NFS_BIND_CODE(0x005df0a0, nfs::memory::FastMemArrayEntries<0x005df0a0u, 4u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x005df0a0, nfs::memory::FastMemArrayEntries<0x005df0a0u, 4u>::Allocate);
NFS_BIND_CODE(0x005df4d0, nfs::memory::FastMemArrayEntries<0x005df4d0u, 4u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x005df4d0, nfs::memory::FastMemArrayEntries<0x005df4d0u, 4u>::Allocate);
NFS_BIND_CODE(0x005df820, nfs::memory::FastMemArrayEntries<0x005df820u, 4u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x005df820, nfs::memory::FastMemArrayEntries<0x005df820u, 4u>::Allocate);
NFS_BIND_CODE(0x005dfdb0, nfs::memory::FastMemArrayEntries<0x005dfdb0u, 16u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x005dfdb0, nfs::memory::FastMemArrayEntries<0x005dfdb0u, 16u>::Allocate);
NFS_BIND_CODE(0x005dfdf0, nfs::memory::FastMemArrayEntries<0x005dfdf0u, 32u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x005dfdf0, nfs::memory::FastMemArrayEntries<0x005dfdf0u, 32u>::Allocate);
NFS_BIND_CODE(0x00608bb0, nfs::memory::FastMemArrayEntries<0x00608bb0u, 4u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x00608bb0, nfs::memory::FastMemArrayEntries<0x00608bb0u, 4u>::Allocate);
NFS_BIND_CODE(0x00608d90, nfs::memory::FastMemArrayEntries<0x00608d90u, 4u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x00608d90, nfs::memory::FastMemArrayEntries<0x00608d90u, 4u>::Allocate);
NFS_BIND_CODE(0x00608ff0, nfs::memory::FastMemArrayEntries<0x00608ff0u, 4u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x00608ff0, nfs::memory::FastMemArrayEntries<0x00608ff0u, 4u>::Allocate);
NFS_BIND_CODE(0x0066d910, nfs::memory::FastMemArrayEntries<0x0066d910u, 8u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x0066d910, nfs::memory::FastMemArrayEntries<0x0066d910u, 8u>::Allocate);
NFS_BIND_CODE(0x006eb000, nfs::memory::FastMemArrayEntries<0x006eb000u, 4u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x006eb000, nfs::memory::FastMemArrayEntries<0x006eb000u, 4u>::Allocate);
NFS_BIND_CODE(0x006eb0d0, nfs::memory::FastMemArrayEntries<0x006eb0d0u, 4u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x006eb0d0, nfs::memory::FastMemArrayEntries<0x006eb0d0u, 4u>::Allocate);
NFS_BIND_CODE(0x006eb190, nfs::memory::FastMemArrayEntries<0x006eb190u, 16u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x006eb190, nfs::memory::FastMemArrayEntries<0x006eb190u, 16u>::Allocate);
NFS_BIND_CODE(0x00702550, nfs::memory::FastMemArrayEntries<0x00702550u, 4u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x00702550, nfs::memory::FastMemArrayEntries<0x00702550u, 4u>::Allocate);
NFS_BIND_CODE(0x00702620, nfs::memory::FastMemArrayEntries<0x00702620u, 4u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x00702620, nfs::memory::FastMemArrayEntries<0x00702620u, 4u>::Allocate);
NFS_BIND_CODE(0x00702750, nfs::memory::FastMemArrayEntries<0x00702750u, 4u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x00702750, nfs::memory::FastMemArrayEntries<0x00702750u, 4u>::Allocate);
NFS_BIND_CODE(0x00702bc0, nfs::memory::FastMemArrayEntries<0x00702bc0u, 4u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x00702bc0, nfs::memory::FastMemArrayEntries<0x00702bc0u, 4u>::Allocate);
NFS_BIND_CODE(0x00702c60, nfs::memory::FastMemArrayEntries<0x00702c60u, 4u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x00702c60, nfs::memory::FastMemArrayEntries<0x00702c60u, 4u>::Allocate);
NFS_BIND_CODE(0x00702db0, nfs::memory::FastMemArrayEntries<0x00702db0u, 4u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x00702db0, nfs::memory::FastMemArrayEntries<0x00702db0u, 4u>::Allocate);
NFS_BIND_CODE(0x0073f610, nfs::memory::FastMemArrayEntries<0x0073f610u, 4u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x0073f610, nfs::memory::FastMemArrayEntries<0x0073f610u, 4u>::Allocate);
NFS_BIND_CODE(0x0073f8e0, nfs::memory::FastMemArrayEntries<0x0073f8e0u, 4u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x0073f8e0, nfs::memory::FastMemArrayEntries<0x0073f8e0u, 4u>::Allocate);
NFS_BIND_CODE(0x00769d00, nfs::memory::FastMemArrayEntries<0x00769d00u, 4u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x00769d00, nfs::memory::FastMemArrayEntries<0x00769d00u, 4u>::Allocate);
NFS_BIND_CODE(0x00769e40, nfs::memory::FastMemArrayEntries<0x00769e40u, 4u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x00769e40, nfs::memory::FastMemArrayEntries<0x00769e40u, 4u>::Allocate);
NFS_BIND_CODE(0x00769f00, nfs::memory::FastMemArrayEntries<0x00769f00u, 4u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x00769f00, nfs::memory::FastMemArrayEntries<0x00769f00u, 4u>::Allocate);
NFS_BIND_CODE(0x0076aa40, nfs::memory::FastMemArrayEntries<0x0076aa40u, 16u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x0076aa40, nfs::memory::FastMemArrayEntries<0x0076aa40u, 16u>::Allocate);
NFS_BIND_CODE(0x0076b050, nfs::memory::FastMemArrayEntries<0x0076b050u, 16u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x0076b050, nfs::memory::FastMemArrayEntries<0x0076b050u, 16u>::Allocate);
NFS_BIND_CODE(0x0046f8d0, nfs::memory::FastMemArrayEntries<0x0046f8d0u, 12u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x0046f8d0, nfs::memory::FastMemArrayEntries<0x0046f8d0u, 12u>::Allocate);
NFS_BIND_CODE(0x0046f9f0, nfs::memory::FastMemArrayEntries<0x0046f9f0u, 12u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x0046f9f0, nfs::memory::FastMemArrayEntries<0x0046f9f0u, 12u>::Allocate);
NFS_BIND_CODE(0x00488380, nfs::memory::FastMemArrayEntries<0x00488380u, 12u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x00488380, nfs::memory::FastMemArrayEntries<0x00488380u, 12u>::Allocate);
NFS_BIND_CODE(0x004b7540, nfs::memory::FastMemArrayEntries<0x004b7540u, 48u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x004b7540, nfs::memory::FastMemArrayEntries<0x004b7540u, 48u>::Allocate);
NFS_BIND_CODE(0x004b7740, nfs::memory::FastMemArrayEntries<0x004b7740u, 12u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x004b7740, nfs::memory::FastMemArrayEntries<0x004b7740u, 12u>::Allocate);
NFS_BIND_CODE(0x004e49b0, nfs::memory::FastMemArrayEntries<0x004e49b0u, 12u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x004e49b0, nfs::memory::FastMemArrayEntries<0x004e49b0u, 12u>::Allocate);
NFS_BIND_CODE(0x00500520, nfs::memory::FastMemArrayEntries<0x00500520u, 24u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x00500520, nfs::memory::FastMemArrayEntries<0x00500520u, 24u>::Allocate);
NFS_BIND_CODE(0x005005c0, nfs::memory::FastMemArrayEntries<0x005005c0u, 24u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x005005c0, nfs::memory::FastMemArrayEntries<0x005005c0u, 24u>::Allocate);
NFS_BIND_CODE(0x005df6c0, nfs::memory::FastMemArrayEntries<0x005df6c0u, 12u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x005df6c0, nfs::memory::FastMemArrayEntries<0x005df6c0u, 12u>::Allocate);
NFS_BIND_CODE(0x005dfb60, nfs::memory::FastMemArrayEntries<0x005dfb60u, 12u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x005dfb60, nfs::memory::FastMemArrayEntries<0x005dfb60u, 12u>::Allocate);
NFS_BIND_CODE(0x005dffa0, nfs::memory::FastMemArrayEntries<0x005dffa0u, 24u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x005dffa0, nfs::memory::FastMemArrayEntries<0x005dffa0u, 24u>::Allocate);
NFS_BIND_CODE(0x005e0080, nfs::memory::FastMemArrayEntries<0x005e0080u, 24u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x005e0080, nfs::memory::FastMemArrayEntries<0x005e0080u, 24u>::Allocate);
NFS_BIND_CODE(0x00608e90, nfs::memory::FastMemArrayEntries<0x00608e90u, 12u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x00608e90, nfs::memory::FastMemArrayEntries<0x00608e90u, 12u>::Allocate);
NFS_BIND_CODE(0x00609170, nfs::memory::FastMemArrayEntries<0x00609170u, 12u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x00609170, nfs::memory::FastMemArrayEntries<0x00609170u, 12u>::Allocate);
NFS_BIND_CODE(0x006094f0, nfs::memory::FastMemArrayEntries<0x006094f0u, 24u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x006094f0, nfs::memory::FastMemArrayEntries<0x006094f0u, 24u>::Allocate);
NFS_BIND_CODE(0x00629630, nfs::memory::FastMemArrayEntries<0x00629630u, 12u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x00629630, nfs::memory::FastMemArrayEntries<0x00629630u, 12u>::Allocate);
NFS_BIND_CODE(0x00655c50, nfs::memory::FastMemArrayEntries<0x00655c50u, 48u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x00655c50, nfs::memory::FastMemArrayEntries<0x00655c50u, 48u>::Allocate);
NFS_BIND_CODE(0x0066ddc0, nfs::memory::FastMemArrayEntries<0x0066ddc0u, 12u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x0066ddc0, nfs::memory::FastMemArrayEntries<0x0066ddc0u, 12u>::Allocate);
NFS_BIND_CODE(0x0066e350, nfs::memory::FastMemArrayEntries<0x0066e350u, 12u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x0066e350, nfs::memory::FastMemArrayEntries<0x0066e350u, 12u>::Allocate);
NFS_BIND_CODE(0x0066e7a0, nfs::memory::FastMemArrayEntries<0x0066e7a0u, 24u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x0066e7a0, nfs::memory::FastMemArrayEntries<0x0066e7a0u, 24u>::Allocate);
NFS_BIND_CODE(0x0066e810, nfs::memory::FastMemArrayEntries<0x0066e810u, 24u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x0066e810, nfs::memory::FastMemArrayEntries<0x0066e810u, 24u>::Allocate);
NFS_BIND_CODE(0x0066e8c0, nfs::memory::FastMemArrayEntries<0x0066e8c0u, 24u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x0066e8c0, nfs::memory::FastMemArrayEntries<0x0066e8c0u, 24u>::Allocate);
NFS_BIND_CODE(0x00695390, nfs::memory::FastMemArrayEntries<0x00695390u, 12u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x00695390, nfs::memory::FastMemArrayEntries<0x00695390u, 12u>::Allocate);
NFS_BIND_CODE(0x00695440, nfs::memory::FastMemArrayEntries<0x00695440u, 12u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x00695440, nfs::memory::FastMemArrayEntries<0x00695440u, 12u>::Allocate);
NFS_BIND_CODE(0x00695670, nfs::memory::FastMemArrayEntries<0x00695670u, 24u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x00695670, nfs::memory::FastMemArrayEntries<0x00695670u, 24u>::Allocate);
NFS_BIND_CODE(0x006eb790, nfs::memory::FastMemArrayEntries<0x006eb790u, 24u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x006eb790, nfs::memory::FastMemArrayEntries<0x006eb790u, 24u>::Allocate);
NFS_BIND_CODE(0x00702e20, nfs::memory::FastMemArrayEntries<0x00702e20u, 24u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x00702e20, nfs::memory::FastMemArrayEntries<0x00702e20u, 24u>::Allocate);
NFS_BIND_CODE(0x00702ea0, nfs::memory::FastMemArrayEntries<0x00702ea0u, 12u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x00702ea0, nfs::memory::FastMemArrayEntries<0x00702ea0u, 12u>::Allocate);
NFS_BIND_CODE(0x00702fe0, nfs::memory::FastMemArrayEntries<0x00702fe0u, 12u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x00702fe0, nfs::memory::FastMemArrayEntries<0x00702fe0u, 12u>::Allocate);
NFS_BIND_CODE(0x00726450, nfs::memory::FastMemArrayEntries<0x00726450u, 24u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x00726450, nfs::memory::FastMemArrayEntries<0x00726450u, 24u>::Allocate);
NFS_BIND_CODE(0x0073fc80, nfs::memory::FastMemArrayEntries<0x0073fc80u, 24u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x0073fc80, nfs::memory::FastMemArrayEntries<0x0073fc80u, 24u>::Allocate);
NFS_BIND_CODE(0x00769d80, nfs::memory::FastMemArrayEntries<0x00769d80u, 48u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x00769d80, nfs::memory::FastMemArrayEntries<0x00769d80u, 48u>::Allocate);
NFS_BIND_CODE(0x0076b400, nfs::memory::FastMemArrayEntries<0x0076b400u, 24u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x0076b400, nfs::memory::FastMemArrayEntries<0x0076b400u, 24u>::Allocate);
NFS_BIND_CODE(0x0076b600, nfs::memory::FastMemArrayEntries<0x0076b600u, 24u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x0076b600, nfs::memory::FastMemArrayEntries<0x0076b600u, 24u>::Allocate);
NFS_BIND_CODE(0x0076b690, nfs::memory::FastMemArrayEntries<0x0076b690u, 24u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x0076b690, nfs::memory::FastMemArrayEntries<0x0076b690u, 24u>::Allocate);
NFS_BIND_CODE(0x0076b830, nfs::memory::FastMemArrayEntries<0x0076b830u, 24u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x0076b830, nfs::memory::FastMemArrayEntries<0x0076b830u, 24u>::Allocate);
NFS_BIND_CODE(0x0078f720, nfs::memory::FastMemArrayEntries<0x0078f720u, 24u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x0078f720, nfs::memory::FastMemArrayEntries<0x0078f720u, 24u>::Allocate);
NFS_BIND_CODE(0x0040bf10, nfs::memory::FastMemArrayEntries<0x0040bf10u, 8u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x0040bf10, nfs::memory::FastMemArrayEntries<0x0040bf10u, 8u>::Allocate);
NFS_BIND_CODE(0x0040c130, nfs::memory::FastMemArrayEntries<0x0040c130u, 8u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x0040c130, nfs::memory::FastMemArrayEntries<0x0040c130u, 8u>::Allocate);
NFS_BIND_CODE(0x0040c530, nfs::memory::FastMemArrayEntries<0x0040c530u, 4u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x0040c530, nfs::memory::FastMemArrayEntries<0x0040c530u, 4u>::Allocate);
NFS_BIND_CODE(0x0040c880, nfs::memory::FastMemArrayEntries<0x0040c880u, 4u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x0040c880, nfs::memory::FastMemArrayEntries<0x0040c880u, 4u>::Allocate);
NFS_BIND_CODE(0x0040c940, nfs::memory::FastMemArrayEntries<0x0040c940u, 4u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x0040c940, nfs::memory::FastMemArrayEntries<0x0040c940u, 4u>::Allocate);
NFS_BIND_CODE(0x0040cb70, nfs::memory::FastMemArrayEntries<0x0040cb70u, 4u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x0040cb70, nfs::memory::FastMemArrayEntries<0x0040cb70u, 4u>::Allocate);
NFS_BIND_CODE(0x0040cc30, nfs::memory::FastMemArrayEntries<0x0040cc30u, 4u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x0040cc30, nfs::memory::FastMemArrayEntries<0x0040cc30u, 4u>::Allocate);
NFS_BIND_CODE(0x0040d0c0, nfs::memory::FastMemArrayEntries<0x0040d0c0u, 4u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x0040d0c0, nfs::memory::FastMemArrayEntries<0x0040d0c0u, 4u>::Allocate);
NFS_BIND_CODE(0x0040d170, nfs::memory::FastMemArrayEntries<0x0040d170u, 4u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x0040d170, nfs::memory::FastMemArrayEntries<0x0040d170u, 4u>::Allocate);
NFS_BIND_CODE(0x0040d610, nfs::memory::FastMemArrayEntries<0x0040d610u, 32u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x0040d610, nfs::memory::FastMemArrayEntries<0x0040d610u, 32u>::Allocate);
NFS_BIND_CODE(0x0040da00, nfs::memory::FastMemArrayEntries<0x0040da00u, 16u>::Allocate);
NFS_DIAGNOSTIC_CODE(0x0040da00, nfs::memory::FastMemArrayEntries<0x0040da00u, 16u>::Allocate);
