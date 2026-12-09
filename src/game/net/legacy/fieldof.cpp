#include "game/net/containers/filtered_list.h"
#include "core/hook.h"

namespace nfs::net {
// 0x0083E560: cdecl1, full +0x34 word in EAX; ECX/EDX are unchanged.
unsigned FilteredList::AssociatedWord([[maybe_unused]] const FilteredList* list) {
    asm volatile("mov 4(%%esp),%%eax\n\tmov 0x34(%%eax),%%eax\n\tret" ::: "memory");
}
}
NFS_BIND_CODE(0x0083e560, nfs::net::FilteredList::AssociatedWord);
NFS_DIAGNOSTIC_CODE(0x0083e560, nfs::net::FilteredList::AssociatedWord);
