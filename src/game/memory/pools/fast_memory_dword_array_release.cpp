#include "game/memory/legacy/memory.h"
#include "core/hook.h"

namespace nfs::memory {
namespace {
// Borrow the genuine stdcall argument homes so null does not read count.
struct __attribute__((may_alias)) DwordArrayReleaseArguments {
    void* block;
    unsigned count;
};
static_assert(sizeof(DwordArrayReleaseArguments) == 8);
static_assert(__builtin_offsetof(DwordArrayReleaseArguments, count) == 4);

__attribute__((noipa, force_align_arg_pointer))
void ReleaseDwordArrayArguments(const volatile DwordArrayReleaseArguments* arguments) {
    void* block = arguments->block;
    if (block != nullptr) {
        const unsigned count = arguments->count;
        const unsigned bytes = count * 4u;
        kFastMem->Free(block, bytes, nullptr);
    }
}
}  // namespace

__attribute__((naked, noipa))
void __attribute__((stdcall)) FastMem::ReleaseDwordArray(void*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\t"
                 "pushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "addl $4, %%esp\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t"
                 "ret $8"
                 : : "i"(&ReleaseDwordArrayArguments) : "eax", "ecx", "edx", "memory");
}

}  // namespace nfs::memory

NFS_BIND_CODE(0x004b6e50, nfs::memory::FastMem::ReleaseDwordArray);
NFS_DIAGNOSTIC_CODE(0x004b6e50, nfs::memory::FastMem::ReleaseDwordArray);
NFS_BIND_CODE(0x004b6ef0, nfs::memory::FastMem::ReleaseDwordArray);
NFS_DIAGNOSTIC_CODE(0x004b6ef0, nfs::memory::FastMem::ReleaseDwordArray);
NFS_BIND_CODE(0x004b73e0, nfs::memory::FastMem::ReleaseDwordArray);
NFS_DIAGNOSTIC_CODE(0x004b73e0, nfs::memory::FastMem::ReleaseDwordArray);
NFS_BIND_CODE(0x004b74b0, nfs::memory::FastMem::ReleaseDwordArray);
NFS_DIAGNOSTIC_CODE(0x004b74b0, nfs::memory::FastMem::ReleaseDwordArray);
NFS_BIND_CODE(0x004b74e0, nfs::memory::FastMem::ReleaseDwordArray);
NFS_DIAGNOSTIC_CODE(0x004b74e0, nfs::memory::FastMem::ReleaseDwordArray);
NFS_BIND_CODE(0x004e48e0, nfs::memory::FastMem::ReleaseDwordArray);
NFS_DIAGNOSTIC_CODE(0x004e48e0, nfs::memory::FastMem::ReleaseDwordArray);
NFS_BIND_CODE(0x005deac0, nfs::memory::FastMem::ReleaseDwordArray);
NFS_DIAGNOSTIC_CODE(0x005deac0, nfs::memory::FastMem::ReleaseDwordArray);
NFS_BIND_CODE(0x005defa0, nfs::memory::FastMem::ReleaseDwordArray);
NFS_DIAGNOSTIC_CODE(0x005defa0, nfs::memory::FastMem::ReleaseDwordArray);
NFS_BIND_CODE(0x005df0d0, nfs::memory::FastMem::ReleaseDwordArray);
NFS_DIAGNOSTIC_CODE(0x005df0d0, nfs::memory::FastMem::ReleaseDwordArray);
NFS_BIND_CODE(0x005df500, nfs::memory::FastMem::ReleaseDwordArray);
NFS_DIAGNOSTIC_CODE(0x005df500, nfs::memory::FastMem::ReleaseDwordArray);
NFS_BIND_CODE(0x005df850, nfs::memory::FastMem::ReleaseDwordArray);
NFS_DIAGNOSTIC_CODE(0x005df850, nfs::memory::FastMem::ReleaseDwordArray);
NFS_BIND_CODE(0x00608be0, nfs::memory::FastMem::ReleaseDwordArray);
NFS_DIAGNOSTIC_CODE(0x00608be0, nfs::memory::FastMem::ReleaseDwordArray);
NFS_BIND_CODE(0x00608dc0, nfs::memory::FastMem::ReleaseDwordArray);
NFS_DIAGNOSTIC_CODE(0x00608dc0, nfs::memory::FastMem::ReleaseDwordArray);
NFS_BIND_CODE(0x00609020, nfs::memory::FastMem::ReleaseDwordArray);
NFS_DIAGNOSTIC_CODE(0x00609020, nfs::memory::FastMem::ReleaseDwordArray);
NFS_BIND_CODE(0x006eb030, nfs::memory::FastMem::ReleaseDwordArray);
NFS_DIAGNOSTIC_CODE(0x006eb030, nfs::memory::FastMem::ReleaseDwordArray);
NFS_BIND_CODE(0x006eb100, nfs::memory::FastMem::ReleaseDwordArray);
NFS_DIAGNOSTIC_CODE(0x006eb100, nfs::memory::FastMem::ReleaseDwordArray);
NFS_BIND_CODE(0x00702580, nfs::memory::FastMem::ReleaseDwordArray);
NFS_DIAGNOSTIC_CODE(0x00702580, nfs::memory::FastMem::ReleaseDwordArray);
NFS_BIND_CODE(0x00702650, nfs::memory::FastMem::ReleaseDwordArray);
NFS_DIAGNOSTIC_CODE(0x00702650, nfs::memory::FastMem::ReleaseDwordArray);
NFS_BIND_CODE(0x007026e0, nfs::memory::FastMem::ReleaseDwordArray);
NFS_DIAGNOSTIC_CODE(0x007026e0, nfs::memory::FastMem::ReleaseDwordArray);
NFS_BIND_CODE(0x00702780, nfs::memory::FastMem::ReleaseDwordArray);
NFS_DIAGNOSTIC_CODE(0x00702780, nfs::memory::FastMem::ReleaseDwordArray);
NFS_BIND_CODE(0x00702bf0, nfs::memory::FastMem::ReleaseDwordArray);
NFS_DIAGNOSTIC_CODE(0x00702bf0, nfs::memory::FastMem::ReleaseDwordArray);
NFS_BIND_CODE(0x00702c90, nfs::memory::FastMem::ReleaseDwordArray);
NFS_DIAGNOSTIC_CODE(0x00702c90, nfs::memory::FastMem::ReleaseDwordArray);
NFS_BIND_CODE(0x0073f640, nfs::memory::FastMem::ReleaseDwordArray);
NFS_DIAGNOSTIC_CODE(0x0073f640, nfs::memory::FastMem::ReleaseDwordArray);
NFS_BIND_CODE(0x0073f910, nfs::memory::FastMem::ReleaseDwordArray);
NFS_DIAGNOSTIC_CODE(0x0073f910, nfs::memory::FastMem::ReleaseDwordArray);
NFS_BIND_CODE(0x00769d30, nfs::memory::FastMem::ReleaseDwordArray);
NFS_DIAGNOSTIC_CODE(0x00769d30, nfs::memory::FastMem::ReleaseDwordArray);
NFS_BIND_CODE(0x00769e70, nfs::memory::FastMem::ReleaseDwordArray);
NFS_DIAGNOSTIC_CODE(0x00769e70, nfs::memory::FastMem::ReleaseDwordArray);
NFS_BIND_CODE(0x00769f30, nfs::memory::FastMem::ReleaseDwordArray);
NFS_DIAGNOSTIC_CODE(0x00769f30, nfs::memory::FastMem::ReleaseDwordArray);

NFS_BIND_CODE(0x0040c560, nfs::memory::FastMem::ReleaseDwordArray);
NFS_DIAGNOSTIC_CODE(0x0040c560, nfs::memory::FastMem::ReleaseDwordArray);
NFS_BIND_CODE(0x0040c8b0, nfs::memory::FastMem::ReleaseDwordArray);
NFS_DIAGNOSTIC_CODE(0x0040c8b0, nfs::memory::FastMem::ReleaseDwordArray);
NFS_BIND_CODE(0x0040c970, nfs::memory::FastMem::ReleaseDwordArray);
NFS_DIAGNOSTIC_CODE(0x0040c970, nfs::memory::FastMem::ReleaseDwordArray);
NFS_BIND_CODE(0x0040cba0, nfs::memory::FastMem::ReleaseDwordArray);
NFS_DIAGNOSTIC_CODE(0x0040cba0, nfs::memory::FastMem::ReleaseDwordArray);
NFS_BIND_CODE(0x0040cc60, nfs::memory::FastMem::ReleaseDwordArray);
NFS_DIAGNOSTIC_CODE(0x0040cc60, nfs::memory::FastMem::ReleaseDwordArray);
NFS_BIND_CODE(0x0040d0f0, nfs::memory::FastMem::ReleaseDwordArray);
NFS_DIAGNOSTIC_CODE(0x0040d0f0, nfs::memory::FastMem::ReleaseDwordArray);
NFS_BIND_CODE(0x0040d1a0, nfs::memory::FastMem::ReleaseDwordArray);
NFS_DIAGNOSTIC_CODE(0x0040d1a0, nfs::memory::FastMem::ReleaseDwordArray);
