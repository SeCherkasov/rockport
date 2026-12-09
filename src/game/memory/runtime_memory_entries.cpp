#include "game/memory/release_transport.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::memory {
// Boundary for address-bound code; C++ consumers call runtime::Allocate directly.
void* AllocateRuntimeStorage(unsigned bytes) { return runtime::Allocate(bytes); }
// Only these address entries need a fixed movement policy. Debug metadata
// words beyond block/bytes are ignored; the caller still removes its packet.
void* ResizeRuntimeStorage(void* block, unsigned bytes) {
    return runtime::Resize(block, bytes, true);
}
void* ExpandRuntimeStorage(void* block, unsigned bytes) {
    return runtime::Resize(block, bytes, false);
}

// The virtual destructor owns deletion. These interface entries have no
// stack arguments; the inner destructor consumes its one deletion flag.
__attribute__((naked, noipa)) void NFS_THISCALL DeleteObjectIfPresent(void*) {
    asm volatile(
        "test %%ecx,%%ecx\n\tje 1f\n\t"
        "mov (%%ecx),%%eax\n\t"
        "push $1\n\t.cfi_adjust_cfa_offset 4\n\tcall *(%%eax)\n\t"
        ".cfi_adjust_cfa_offset -4\n\t1: ret"
        ::: "memory", "cc");
}
}  // namespace nfs::memory

NFS_BIND_CODE(0x005a0c10, nfs::memory::DeleteObjectIfPresent);
NFS_DIAGNOSTIC_CODE(0x005a0c10, nfs::memory::DeleteObjectIfPresent);
NFS_BIND_CODE(0x006452c0, nfs::memory::DeleteObjectIfPresent);
NFS_DIAGNOSTIC_CODE(0x006452c0, nfs::memory::DeleteObjectIfPresent);
NFS_BIND_CODE(0x00738930, nfs::memory::DeleteObjectIfPresent);
NFS_DIAGNOSTIC_CODE(0x00738930, nfs::memory::DeleteObjectIfPresent);
NFS_BIND_CODE(0x00742270, nfs::memory::DeleteObjectIfPresent);
NFS_DIAGNOSTIC_CODE(0x00742270, nfs::memory::DeleteObjectIfPresent);
NFS_BIND_CODE(0x007476c0, nfs::memory::DeleteObjectIfPresent);
NFS_DIAGNOSTIC_CODE(0x007476c0, nfs::memory::DeleteObjectIfPresent);
NFS_BIND_CODE(0x00781f20, nfs::memory::DeleteObjectIfPresent);
NFS_DIAGNOSTIC_CODE(0x00781f20, nfs::memory::DeleteObjectIfPresent);
NFS_BIND_CODE(0x00783320, nfs::memory::DeleteObjectIfPresent);
NFS_DIAGNOSTIC_CODE(0x00783320, nfs::memory::DeleteObjectIfPresent);

NFS_BIND_CODE(0x00652ad0, nfs::memory::AllocateRuntimeStorage);
NFS_DIAGNOSTIC_CODE(0x00652ad0, nfs::memory::AllocateRuntimeStorage);
NFS_BIND_CODE(0x007c66d0, nfs::memory::AllocateRuntimeStorage);
NFS_DIAGNOSTIC_CODE(0x007c66d0, nfs::memory::AllocateRuntimeStorage);
NFS_BIND_CODE(0x00652ac0, nfs::memory::AllocateRuntimeStorage);
NFS_DIAGNOSTIC_CODE(0x00652ac0, nfs::memory::AllocateRuntimeStorage);
NFS_BIND_CODE(0x00460850, nfs::memory::AllocateRuntimeStorage);
NFS_DIAGNOSTIC_CODE(0x00460850, nfs::memory::AllocateRuntimeStorage);
NFS_BIND_CODE(0x0065c850, nfs::memory::AllocateRuntimeStorage);
NFS_DIAGNOSTIC_CODE(0x0065c850, nfs::memory::AllocateRuntimeStorage);

// External debug-CRT addresses and their ordinary allocation aliases share
// the canonical payload contract; unused trailing metadata never owns storage.
NFS_BIND_CODE(0x007c6700, nfs::memory::AllocateRuntimeStorage);
NFS_DIAGNOSTIC_CODE(0x007c6700, nfs::memory::AllocateRuntimeStorage);
NFS_BIND_CODE(0x007c6b60, nfs::memory::runtime::AllocateZeroed);
NFS_DIAGNOSTIC_CODE(0x007c6b60, nfs::memory::runtime::AllocateZeroed);
NFS_BIND_CODE(0x007c6bf0, nfs::memory::ResizeRuntimeStorage);
NFS_DIAGNOSTIC_CODE(0x007c6bf0, nfs::memory::ResizeRuntimeStorage);
NFS_BIND_CODE(0x007c71c0, nfs::memory::ExpandRuntimeStorage);
NFS_DIAGNOSTIC_CODE(0x007c71c0, nfs::memory::ExpandRuntimeStorage);
NFS_BIND_CODE(0x007c7290, nfs::memory::runtime::Release);
NFS_DIAGNOSTIC_CODE(0x007c7290, nfs::memory::runtime::Release);
NFS_BIND_CODE(0x007c7300, nfs::memory::runtime::Release);
NFS_DIAGNOSTIC_CODE(0x007c7300, nfs::memory::runtime::Release);
NFS_BIND_CODE(0x007c7730, nfs::memory::runtime::Size);
NFS_DIAGNOSTIC_CODE(0x007c7730, nfs::memory::runtime::Size);
NFS_BIND_CODE(0x007c6b30, nfs::memory::runtime::AllocateZeroed);
NFS_DIAGNOSTIC_CODE(0x007c6b30, nfs::memory::runtime::AllocateZeroed);
NFS_BIND_CODE(0x007c6bc0, nfs::memory::ResizeRuntimeStorage);
NFS_DIAGNOSTIC_CODE(0x007c6bc0, nfs::memory::ResizeRuntimeStorage);
NFS_BIND_CODE(0x007c7190, nfs::memory::ExpandRuntimeStorage);
NFS_DIAGNOSTIC_CODE(0x007c7190, nfs::memory::ExpandRuntimeStorage);
NFS_BIND_CODE(0x007c7270, nfs::memory::runtime::Release);
NFS_DIAGNOSTIC_CODE(0x007c7270, nfs::memory::runtime::Release);
NFS_BIND_CODE(0x007c7710, nfs::memory::runtime::Size);
NFS_DIAGNOSTIC_CODE(0x007c7710, nfs::memory::runtime::Size);

namespace nfs::memory::runtime {
// Only raw-result callers and address entries need this physical boundary.
// Retain the original EAX=block seed, EBP frame and two-word call packet:
// even an early void return must expose the same unspecified machine reply.
__attribute__((naked)) unsigned ReleaseUnspecified([[maybe_unused]] void* block) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ebp\n\t"
        ".cfi_def_cfa_offset 8\n\t"
        ".cfi_offset ebp,-8\n\t"
        "mov ebp,esp\n\t"
        ".cfi_def_cfa_register ebp\n\t"
        "push 1\n\t"
        "mov eax,DWORD PTR [ebp+8]\n\t"
        "push eax\n\t"
        "call %P[release]\n\t"
        "add esp,8\n\t"
        "pop ebp\n\t"
        ".cfi_def_cfa esp,4\n\t"
        ".cfi_restore ebp\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        : : [release] "i"(&Release));
}
}  // namespace nfs::memory::runtime

// External addresses share the one raw-result boundary. Ordinary game
// consumers call the void Release API directly; unread metadata stays scratch.
NFS_BIND_CODE(0x00652b00, nfs::memory::runtime::ReleaseUnspecified);
NFS_DIAGNOSTIC_CODE(0x00652b00, nfs::memory::runtime::ReleaseUnspecified);
NFS_BIND_CODE(0x00652b10, nfs::memory::runtime::ReleaseUnspecified);
NFS_DIAGNOSTIC_CODE(0x00652b10, nfs::memory::runtime::ReleaseUnspecified);
NFS_BIND_CODE(0x00460860, nfs::memory::runtime::ReleaseUnspecified);
NFS_DIAGNOSTIC_CODE(0x00460860, nfs::memory::runtime::ReleaseUnspecified);
NFS_BIND_CODE(0x00654980, nfs::memory::runtime::ReleaseUnspecified);
NFS_DIAGNOSTIC_CODE(0x00654980, nfs::memory::runtime::ReleaseUnspecified);
NFS_BIND_CODE(0x00652b20, nfs::memory::runtime::ReleaseUnspecified);
NFS_DIAGNOSTIC_CODE(0x00652b20, nfs::memory::runtime::ReleaseUnspecified);
NFS_BIND_CODE(0x00652b30, nfs::memory::runtime::ReleaseUnspecified);
NFS_DIAGNOSTIC_CODE(0x00652b30, nfs::memory::runtime::ReleaseUnspecified);
NFS_BIND_CODE(0x00652b40, nfs::memory::runtime::ReleaseUnspecified);
NFS_DIAGNOSTIC_CODE(0x00652b40, nfs::memory::runtime::ReleaseUnspecified);
NFS_BIND_CODE(0x00652b50, nfs::memory::runtime::ReleaseUnspecified);
NFS_DIAGNOSTIC_CODE(0x00652b50, nfs::memory::runtime::ReleaseUnspecified);
NFS_BIND_CODE(0x00652b60, nfs::memory::runtime::ReleaseUnspecified);
NFS_DIAGNOSTIC_CODE(0x00652b60, nfs::memory::runtime::ReleaseUnspecified);
NFS_BIND_CODE(0x00652b70, nfs::memory::runtime::ReleaseUnspecified);
NFS_DIAGNOSTIC_CODE(0x00652b70, nfs::memory::runtime::ReleaseUnspecified);
NFS_BIND_CODE(0x007c7250, nfs::memory::runtime::ReleaseUnspecified);
NFS_DIAGNOSTIC_CODE(0x007c7250, nfs::memory::runtime::ReleaseUnspecified);
