#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/database/attribute_entries.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
}  // namespace nfs::attrib



namespace nfs::attrib {

// 0x0045A470: only the admitted branch replaces ECX; the original key
// remains at S4 through the exact tail into the collection owner.
void NFS_THISCALL __attribute__((naked, noipa))
CollectionHandle::SetParentIfWritable(CollectionHandle*, unsigned) {
    asm volatile(
        "testb $%c0, %c1(%%ecx)\n\t"
        "jz 1f\n\t"
        "movl %c2(%%ecx), %%ecx\n\t"
        "testl %%ecx, %%ecx\n\t"
        "jz 1f\n\t"
        "jmp %c3\n\t"
        "1: ret $4"
        :: "i"(kHandleFlagOwnsData), "i"(offsetof(CollectionHandle, flags)),
           "i"(offsetof(CollectionHandle, collection)),
           "i"(&Collection::SetParentByKey) : "memory");
}

// Keep the incoming key at S4 for the native tail. On rejection only AL is
// defined; the upper EAX bits and the physical caller frame stay intact.
bool NFS_THISCALL __attribute__((naked, noipa))
CollectionHandle::RemoveAttributeIfWritable(CollectionHandle*, unsigned) {
    asm volatile(
        "movb %c0(%%ecx), %%dl\n\t"
        "xorb %%al, %%al\n\t"
        "testb $%c2, %%dl\n\t"
        "jz 1f\n\t"
        "movl %c1(%%ecx), %%ecx\n\t"
        "testl %%ecx, %%ecx\n\t"
        "jz 1f\n\t"
        "jmp %c3\n\t"
        "1: ret $4"
        :: "i"(offsetof(CollectionHandle, flags)),
           "i"(offsetof(CollectionHandle, collection)),
           "i"(kHandleFlagOwnsData),
           "i"(&::nfs::attrib::RemoveAttribute)
        : "memory");
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0045a470, nfs::attrib::CollectionHandle::SetParentIfWritable);
NFS_DIAGNOSTIC_CODE(0x0045a470, nfs::attrib::CollectionHandle::SetParentIfWritable);
NFS_BIND_CODE(0x004596e0, nfs::attrib::CollectionHandle::RemoveAttributeIfWritable);
NFS_DIAGNOSTIC_CODE(0x004596e0, nfs::attrib::CollectionHandle::RemoveAttributeIfWritable);
