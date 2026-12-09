#include "game/memory/legacy/memory.h"
#include "game/stl/original_data/low_rdata.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory {
namespace {
struct __attribute__((may_alias)) ArrayReleaseArguments {
    void* block;
    unsigned count;
};
static_assert(sizeof(ArrayReleaseArguments) == 8);
static_assert(__builtin_offsetof(ArrayReleaseArguments, count) == 4);

// Only the width and fixed tag differ among these original allocator entries.
// The count remains in its genuine physical home until after the null gate.
template <unsigned Words, bool Tagged>
__attribute__((noipa, force_align_arg_pointer))
void ReleaseArrayArguments(const volatile ArrayReleaseArguments* arguments) {
    void* block = arguments->block;
    if (block != nullptr) {
        const unsigned count = arguments->count;
        const unsigned bytes = count * (Words * 4u);
        const char* tag = nullptr;
        if constexpr (Tagged) {
            tag = reinterpret_cast<const char*>(NFS_AT_INT(stlPoolTag));
        }
        kFastMem->Free(block, bytes, tag);
    }
}
}  // namespace

__attribute__((naked, noipa))
void __attribute__((stdcall)) FastMem::ReleaseTripleWordArray(void*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\t"
                 "pushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "addl $4, %%esp\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t"
                 "ret $8"
                 : : "i"(&ReleaseArrayArguments<3, false>) : "eax", "ecx", "edx", "memory");
}

__attribute__((naked, noipa))
void __attribute__((stdcall)) FastMem::ReleaseTaggedDwordArray(void*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\t"
                 "pushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "addl $4, %%esp\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t"
                 "ret $8"
                 : : "i"(&ReleaseArrayArguments<1, true>) : "eax", "ecx", "edx", "memory");
}

__attribute__((naked, noipa))
void __attribute__((stdcall)) FastMem::ReleaseTaggedTripleWordArray(void*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\t"
                 "pushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "addl $4, %%esp\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t"
                 "ret $8"
                 : : "i"(&ReleaseArrayArguments<3, true>) : "eax", "ecx", "edx", "memory");
}

__attribute__((naked, noipa))
void __attribute__((stdcall)) FastMem::ReleaseTaggedSixWordArray(void*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\t"
                 "pushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "addl $4, %%esp\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t"
                 "ret $8"
                 : : "i"(&ReleaseArrayArguments<6, true>) : "eax", "ecx", "edx", "memory");
}

}  // namespace nfs::memory

NFS_BIND_CODE(0x00452fc0, nfs::memory::FastMem::ReleaseTaggedTripleWordArray);
NFS_DIAGNOSTIC_CODE(0x00452fc0, nfs::memory::FastMem::ReleaseTaggedTripleWordArray);
NFS_BIND_CODE(0x00453030, nfs::memory::FastMem::ReleaseTaggedTripleWordArray);
NFS_DIAGNOSTIC_CODE(0x00453030, nfs::memory::FastMem::ReleaseTaggedTripleWordArray);
NFS_BIND_CODE(0x0046f710, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_DIAGNOSTIC_CODE(0x0046f710, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_BIND_CODE(0x0046fa20, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_DIAGNOSTIC_CODE(0x0046fa20, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_BIND_CODE(0x004883b0, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_DIAGNOSTIC_CODE(0x004883b0, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_BIND_CODE(0x004b7770, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_DIAGNOSTIC_CODE(0x004b7770, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_BIND_CODE(0x004e47a0, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_DIAGNOSTIC_CODE(0x004e47a0, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_BIND_CODE(0x005deec0, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_DIAGNOSTIC_CODE(0x005deec0, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_BIND_CODE(0x005dfb90, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_DIAGNOSTIC_CODE(0x005dfb90, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_BIND_CODE(0x00608a50, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_DIAGNOSTIC_CODE(0x00608a50, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_BIND_CODE(0x00608d00, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_DIAGNOSTIC_CODE(0x00608d00, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_BIND_CODE(0x00629660, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_DIAGNOSTIC_CODE(0x00629660, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_BIND_CODE(0x0066d3f0, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_DIAGNOSTIC_CODE(0x0066d3f0, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_BIND_CODE(0x0066e380, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_DIAGNOSTIC_CODE(0x0066e380, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_BIND_CODE(0x00695050, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_DIAGNOSTIC_CODE(0x00695050, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_BIND_CODE(0x006953c0, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_DIAGNOSTIC_CODE(0x006953c0, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_BIND_CODE(0x006cc3f0, nfs::memory::FastMem::ReleaseTaggedTripleWordArray);
NFS_DIAGNOSTIC_CODE(0x006cc3f0, nfs::memory::FastMem::ReleaseTaggedTripleWordArray);
NFS_BIND_CODE(0x007028a0, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_DIAGNOSTIC_CODE(0x007028a0, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_BIND_CODE(0x00702a80, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_DIAGNOSTIC_CODE(0x00702a80, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_BIND_CODE(0x0040bda0, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_DIAGNOSTIC_CODE(0x0040bda0, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_BIND_CODE(0x0040be80, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_DIAGNOSTIC_CODE(0x0040be80, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_BIND_CODE(0x0040c040, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_DIAGNOSTIC_CODE(0x0040c040, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_BIND_CODE(0x0040c350, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_DIAGNOSTIC_CODE(0x0040c350, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_BIND_CODE(0x0040c400, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_DIAGNOSTIC_CODE(0x0040c400, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_BIND_CODE(0x0040ca10, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_DIAGNOSTIC_CODE(0x0040ca10, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_BIND_CODE(0x0040cd00, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_DIAGNOSTIC_CODE(0x0040cd00, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_BIND_CODE(0x0040d010, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_DIAGNOSTIC_CODE(0x0040d010, nfs::memory::FastMem::ReleaseTripleWordArray);
NFS_BIND_CODE(0x00578080, nfs::memory::FastMem::ReleaseTaggedSixWordArray);
NFS_DIAGNOSTIC_CODE(0x00578080, nfs::memory::FastMem::ReleaseTaggedSixWordArray);
NFS_BIND_CODE(0x00578120, nfs::memory::FastMem::ReleaseTaggedSixWordArray);
NFS_DIAGNOSTIC_CODE(0x00578120, nfs::memory::FastMem::ReleaseTaggedSixWordArray);
NFS_BIND_CODE(0x00629500, nfs::memory::FastMem::ReleaseTaggedSixWordArray);
NFS_DIAGNOSTIC_CODE(0x00629500, nfs::memory::FastMem::ReleaseTaggedSixWordArray);
NFS_BIND_CODE(0x00655360, nfs::memory::FastMem::ReleaseTaggedSixWordArray);
NFS_DIAGNOSTIC_CODE(0x00655360, nfs::memory::FastMem::ReleaseTaggedSixWordArray);
NFS_BIND_CODE(0x006cc610, nfs::memory::FastMem::ReleaseTaggedSixWordArray);
NFS_DIAGNOSTIC_CODE(0x006cc610, nfs::memory::FastMem::ReleaseTaggedSixWordArray);
NFS_BIND_CODE(0x0076a660, nfs::memory::FastMem::ReleaseTaggedSixWordArray);
NFS_DIAGNOSTIC_CODE(0x0076a660, nfs::memory::FastMem::ReleaseTaggedSixWordArray);
NFS_BIND_CODE(0x004b7280, nfs::memory::FastMem::ReleaseTaggedDwordArray);
NFS_DIAGNOSTIC_CODE(0x004b7280, nfs::memory::FastMem::ReleaseTaggedDwordArray);
NFS_BIND_CODE(0x00702f40, nfs::memory::FastMem::ReleaseTaggedDwordArray);
NFS_DIAGNOSTIC_CODE(0x00702f40, nfs::memory::FastMem::ReleaseTaggedDwordArray);
NFS_BIND_CODE(0x00702f70, nfs::memory::FastMem::ReleaseTaggedDwordArray);
NFS_DIAGNOSTIC_CODE(0x00702f70, nfs::memory::FastMem::ReleaseTaggedDwordArray);
