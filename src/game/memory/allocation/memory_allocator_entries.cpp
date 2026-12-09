#include "game/memory/allocation/memory_allocator.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/memory/release_transport.h"
#include "game/memory/scalar_deleting_entry.h"
#include "game/video/original_data/objects.h"

namespace nfs::memory {

void* NFS_THISCALL Construct_463d40(void* self) {
    static_cast<MemoryAllocator*>(self)->Initialize();
    return self;
}

unsigned NFS_THISCALL MemoryAllocator_AddReference_460b90(void* self) {
    return static_cast<MemoryAllocator*>(self)->AddReference();
}

unsigned NFS_THISCALL MemoryAllocator_ReleaseReference_460ba0(void* self) {
    return static_cast<MemoryAllocator*>(self)->ReleaseReference();
}

void* NFS_STDCALL AllocWithOptions_466190(
    unsigned size, const MemoryAllocationOption* options) {
    return MemoryAllocator::Allocate(size, options);
}

// Preserve the current void interface; the native heap callee's incidental
// EAX is outside this entry's proved result contract.
void NFS_THISCALL bMemoryAllocator_Free(void*, void* block, unsigned) {
    MemoryAllocator::Free(block);
}


namespace {

__attribute__((naked, noipa))
void NFS_THISCALL RestoreAllocatorBase(MemoryAllocator*) {
    asm volatile("movl $%c[table],(%%ecx)\n\tret"
                 : : [table] "i"(NFS_AT(rdata_00894238)) : "memory");
}

__attribute__((naked, noipa))
MemoryAllocator* NFS_THISCALL DeleteAllocatorBase(MemoryAllocator*, unsigned) {
    NFS_DELETE_AFTER_BASE_DISPATCH(NFS_AT(rdata_00894238), &memory::runtime::ReleaseUnspecified);
}

// This derived table restores its base through a call before reading flags.
__attribute__((naked, noipa))
MemoryAllocator* NFS_THISCALL DeleteConstructedAllocator(MemoryAllocator*, unsigned) {
    asm volatile(
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "mov %%ecx,%%esi\n\tcall %P[reset]\n\ttestb $1,8(%%esp)\n\tjz 1f\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[release]\n\t"
        "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "1: mov %%esi,%%eax\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret $4"
        : : [reset] "i"(&RestoreAllocatorBase), [release] "i"(&runtime::ReleaseUnspecified)
        : "memory", "cc");
}

// The allocator slot in the secondary table consumes the cdecl word in ECX.
__attribute__((naked, noipa))
MemoryAllocator* NFS_THISCALL DeleteSecondaryAllocatorBase(MemoryAllocator*, unsigned) {
    asm volatile(
        "testb $1,4(%%esp)\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "mov %%ecx,%%esi\n\tmovl $%c[table],(%%esi)\n\tjz 1f\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[release]\n\t"
        "pop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t"
        "1: mov %%esi,%%eax\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret $4"
        : : [table] "i"(NFS_AT(rdata_00894238)), [release] "i"(&runtime::ReleaseUnspecified)
        : "memory", "cc");
}

// The codec's allocator slot tests the caller word through its EBP frame.
__attribute__((naked, noipa))
MemoryAllocator* NFS_THISCALL DeleteVideoCodecAllocator(MemoryAllocator*, unsigned) {
    NFS_DELETE_AFTER_FRAMED_BASE_DISPATCH(NFS_AT(rdata_00894238), &runtime::ReleaseUnspecified);
}

}  // namespace
}  // namespace nfs::memory

NFS_BIND_CODE(0x00463d40, nfs::memory::Construct_463d40);
NFS_DIAGNOSTIC_CODE(0x00463d40, nfs::memory::Construct_463d40);
NFS_BIND_CODE(0x00460730, nfs::memory::DeleteAllocatorBase);
NFS_DIAGNOSTIC_CODE(0x00460730, nfs::memory::DeleteAllocatorBase);
NFS_BIND_CODE(0x00460750, nfs::memory::RestoreAllocatorBase);
NFS_DIAGNOSTIC_CODE(0x00460750, nfs::memory::RestoreAllocatorBase);
NFS_BIND_CODE(0x00463d60, nfs::memory::DeleteConstructedAllocator);
NFS_DIAGNOSTIC_CODE(0x00463d60, nfs::memory::DeleteConstructedAllocator);
NFS_BIND_CODE(0x00831560, nfs::memory::DeleteSecondaryAllocatorBase);
NFS_DIAGNOSTIC_CODE(0x00831560, nfs::memory::DeleteSecondaryAllocatorBase);
NFS_BIND_CODE(0x007fa32b, nfs::memory::DeleteVideoCodecAllocator);
NFS_DIAGNOSTIC_CODE(0x007fa32b, nfs::memory::DeleteVideoCodecAllocator);
NFS_BIND_CODE(0x00460b90, nfs::memory::MemoryAllocator_AddReference_460b90);
NFS_DIAGNOSTIC_CODE(0x00460b90, nfs::memory::MemoryAllocator_AddReference_460b90);
NFS_BIND_CODE(0x00460ba0, nfs::memory::MemoryAllocator_ReleaseReference_460ba0);
NFS_DIAGNOSTIC_CODE(0x00460ba0, nfs::memory::MemoryAllocator_ReleaseReference_460ba0);
NFS_BIND_CODE(0x00466190, nfs::memory::AllocWithOptions_466190);
NFS_DIAGNOSTIC_CODE(0x00466190, nfs::memory::AllocWithOptions_466190);
NFS_BIND_CODE(0x00465800, nfs::memory::bMemoryAllocator_Free);
NFS_DIAGNOSTIC_CODE(0x00465800, nfs::memory::bMemoryAllocator_Free);
