#include "game/memory/routing/item_registry.h"
#include "core/hook.h"

namespace nfs::memory {
MemoryItemOwner* MemoryItemRegistry::Find(unsigned) {
    asm volatile(
        // Capture the head before reading original S4.
        "movl %c1,%%eax\n\tmovl 4(%%esp),%%edx\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : "i"(&MemoryItemRegistry::FindFromLink), "i"(&detail::memoryItemRegistrySentinel)
        : "memory");
}

unsigned NFS_THISCALL MemoryItemRegistry::Contains(MemoryItemOwner*, unsigned) {
    asm volatile(
        "movl 4(%%esp),%%eax\n\tmovl 0xc(%%ecx),%%edx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : "i"(&MemoryItemRegistry::MatchReply) : "memory");
}

unsigned NFS_THISCALL MemoryItemRegistry::Dispatch(MemoryItemOwner*, RoutedMemoryItem*) {
    asm volatile(
        // Native owner-key read precedes saving ESI and capturing original S4.
        "movl 0xc(%%ecx),%%edx\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "movl 8(%%esp),%%esi\n\tmovl 4(%%esi),%%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "testl %%eax,%%eax\n\tjz 1f\n\tmovl %%eax,%%ecx\n\t"
        // The private worker has fully unwound. This packet is at native S-8.
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(4575568) "\n\t.cfi_adjust_cfa_offset -4\n\t"
        // Preserve all provider EAX bits except AL, including late ESI restore.
        "movb $1,%%al\n\tjmp 2f\n\t1: xorb %%al,%%al\n\t"
        "2: popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret $4"
        : : "i"(&MemoryItemRegistry::ResolveRecipient) : "memory");
}
}  // namespace nfs::memory

NFS_BIND_CODE(0x00462610, nfs::memory::MemoryItemRegistry::Find);
NFS_DIAGNOSTIC_CODE(0x00462610, nfs::memory::MemoryItemRegistry::Find);
NFS_BIND_CODE(0x00462650, nfs::memory::MemoryItemRegistry::Contains);
NFS_DIAGNOSTIC_CODE(0x00462650, nfs::memory::MemoryItemRegistry::Contains);
NFS_BIND_CODE(0x00462670, nfs::memory::MemoryItemRegistry::Dispatch);
NFS_DIAGNOSTIC_CODE(0x00462670, nfs::memory::MemoryItemRegistry::Dispatch);
