#include "game/net/containers/filtered_list.h"
#include "core/hook.h"

namespace nfs::net {
extern "C" FilteredList* FilteredListCreate(const volatile unsigned*);
extern "C" void* FilteredListAppend(FilteredList*, void* const volatile*);

// Native 83E020 has only the EBX receiver; the C++ worker realigns native4.
__attribute__((naked)) int FilteredList::GrowSlotsNative() {
    asm volatile(
        "push %%ebx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "lea 4(%%esp), %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret" :: "i"(&FilteredList::GrowSlots) : "memory");
}

// Only late public argument cells are forwarded; private native saves are not cloned.
__attribute__((naked)) FilteredList* FilteredList::Create(unsigned, unsigned, unsigned) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "addl $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : "i"(&FilteredListCreate) : "memory");
}
__attribute__((naked)) void* FilteredList::Append(FilteredList*, void*) {
    asm volatile(
        "leal 8(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl 8(%%esp)\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "addl $8, %%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\t"
        "ret\n\t"
        : : "i"(&FilteredListAppend) : "memory");
}
} // namespace nfs::net
NFS_BIND_CODE(0x0083e150, nfs::net::FilteredList::Create);
NFS_DIAGNOSTIC_CODE(0x0083e150, nfs::net::FilteredList::Create);
NFS_BIND_CODE(0x0083e220, nfs::net::FilteredList::Append);
NFS_DIAGNOSTIC_CODE(0x0083e220, nfs::net::FilteredList::Append);

NFS_BIND_CODE(0x0083e020, nfs::net::FilteredList::GrowSlotsNative);
NFS_DIAGNOSTIC_CODE(0x0083e020, nfs::net::FilteredList::GrowSlotsNative);
