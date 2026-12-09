#include "game/memory/routing/item_owner_lifetime.h"
#include "core/hook.h"
#include "platform/native_frame_unwind.h"

namespace nfs::memory {
namespace {
// 0x008CBFCC has a single state: state 0 unlinks the base owner.
constexpr platform::NativeCleanupStep kUnwindSteps[] = {
    {-1, &MemoryItemOwnerLifetime::UnwindBase},
};
constexpr platform::NativeCleanupPlan kCleanupPlan{kUnwindSteps};
}  // namespace

void* NFS_THISCALL MemoryItemOwnerLifetime::Destroy(MemoryItemOwner*) {
    asm volatile(
        "pushl $-1\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $%c1\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl %%fs:0,%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl %%esp,%%fs:0\n\t"
        // The native EH record remains at S-12; its saved self is actual S-16.
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        // Own stores may alias the previous-registration cell: reload it late.
        "movl 4(%%esp),%%ecx\n\tmovl %%ecx,%%fs:0\n\t"
        "addl $16,%%esp\n\t.cfi_adjust_cfa_offset -16\n\tret"
        : : "i"(&MemoryItemOwnerLifetime::Retire),
            "i"(&platform::NativeCleanupHandler<kCleanupPlan>) : "memory");
}

MemoryItemOwner* NFS_THISCALL MemoryItemOwnerLifetime::Delete(MemoryItemOwner*, unsigned) {
    asm volatile(
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "movl %%ecx,%%esi\n\tcall %P0\n\t"
        "testb $1,8(%%esp)\n\tjz 1f\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(6630144) "\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "1: movl %%esi,%%eax\n\tpopl %%esi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret $4"
        : : "i"(&MemoryItemOwnerLifetime::Destroy) : "memory");
}

void* NFS_THISCALL MemoryItemOwnerLifetime::UnlinkBase(MemoryItemOwner*) {
    // Native unwind tail entries inherit EAX=next, ECX=previous and untouched flags.
    asm volatile(
        "movl $" NFS_ASM_AT(rdata_00894264, +0x0, 0x00894264) ",(%%ecx)\n\t"
        "movl 4(%%ecx),%%eax\n\tmovl 8(%%ecx),%%ecx\n\t"
        "movl %%eax,(%%ecx)\n\tmovl %%ecx,4(%%eax)\n\tret"
        : : : "memory");
}

MemoryItemOwner* NFS_THISCALL MemoryItemOwnerLifetime::DeleteBase(MemoryItemOwner*, unsigned) {
    asm volatile(
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "movl %%ecx,%%esi\n\tcall %P0\n\t"
        "testb $1,8(%%esp)\n\tjz 1f\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(6630144) "\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "1: movl %%esi,%%eax\n\tpopl %%esi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret $4"
        : : "i"(&MemoryItemOwnerLifetime::UnlinkBase) : "memory");
}

NFS_TAKES_EBP_CDECL void MemoryItemOwnerLifetime::UnwindBase() {
    asm volatile("movl -0x10(%%ebp),%%ecx\n\tjmp %P0"
        : : "i"(&MemoryItemOwnerLifetime::UnlinkBase) : "memory");
}
}  // namespace nfs::memory

NFS_BIND_CODE(0x004625f0, nfs::memory::MemoryItemOwnerLifetime::UnlinkBase);
NFS_DIAGNOSTIC_CODE(0x004625f0, nfs::memory::MemoryItemOwnerLifetime::UnlinkBase);
NFS_BIND_CODE(0x00464320, nfs::memory::MemoryItemOwnerLifetime::DeleteBase);
NFS_DIAGNOSTIC_CODE(0x00464320, nfs::memory::MemoryItemOwnerLifetime::DeleteBase);
NFS_BIND_CODE(0x00462790, nfs::memory::MemoryItemOwnerLifetime::Destroy);
NFS_DIAGNOSTIC_CODE(0x00462790, nfs::memory::MemoryItemOwnerLifetime::Destroy);
NFS_BIND_CODE(0x00464340, nfs::memory::MemoryItemOwnerLifetime::Delete);
NFS_DIAGNOSTIC_CODE(0x00464340, nfs::memory::MemoryItemOwnerLifetime::Delete);
