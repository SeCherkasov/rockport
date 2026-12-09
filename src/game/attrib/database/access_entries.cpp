#include "game/attrib/instances/attrib.h"
#include "core/hook.h"

namespace nfs::attrib {
void* NFS_THISCALL GetArrayElement(Array* array, int index) {
    return array->ElementPointer(static_cast<unsigned>(index));
}
unsigned NFS_THISCALL ArrayGetCount(const Array* array) { return array->Count(); }
unsigned NFS_THISCALL HashIndex(const Collection* collection, unsigned key) {
    return reinterpret_cast<const EntryTable*>(collection)->FindIndex(key);
}
Entry* NFS_THISCALL FindOwnEntry(EntryTable* table, unsigned key) {
    return table->FindOwnEntry(key);
}
unsigned NFS_THISCALL NextOccupiedSlot(const EntryTable* table, unsigned slot) {
    return table->NextOccupiedSlot(slot);
}
Entry* NFS_THISCALL FindEntry(Collection* collection, unsigned key,
                             Collection** owner) {
    return Collection::FindEntry(collection, key, owner);
}
void* NFS_THISCALL GetValuePtrInCollection(Collection* collection,
                                          unsigned key, int index) {
    return Collection::ValuePointer(collection, key, index);
}
// Retain the narrow external tail entry, including ECX=0 on its null path.
void* NFS_THISCALL GetValuePtr([[maybe_unused]] void*,
                               [[maybe_unused]] unsigned,
                               [[maybe_unused]] int) {
    // The null collection path must leave ECX zero; the nonempty path reuses
    // the incoming two-word frame through the original tail entry.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "mov ecx,DWORD PTR [ecx+0x4]\n\t"  // 0x00454810
        "test ecx,ecx\n\t"  // 0x00454813
        "je L_attrib_00454810_0045481c_%=\n\t"  // 0x00454815
        "jmp " NFS_ASM_CODE(4538768) "\n\t"  // 0x00454817
        "L_attrib_00454810_0045481c_%=:\n\t"
        "xor eax,eax\n\t"  // 0x0045481C
        "ret 0x8\n\t"  // 0x0045481E
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00453890, nfs::attrib::GetArrayElement);
NFS_DIAGNOSTIC_CODE(0x00453890, nfs::attrib::GetArrayElement);
NFS_BIND_CODE(0x00451170, nfs::attrib::ArrayGetCount);
NFS_DIAGNOSTIC_CODE(0x00451170, nfs::attrib::ArrayGetCount);
NFS_BIND_CODE(0x00452940, nfs::attrib::ArrayGetCount);
NFS_DIAGNOSTIC_CODE(0x00452940, nfs::attrib::ArrayGetCount);
NFS_BIND_CODE(0x005dc8e0, nfs::attrib::ArrayGetCount);
NFS_DIAGNOSTIC_CODE(0x005dc8e0, nfs::attrib::ArrayGetCount);
NFS_BIND_CODE(0x00453a20, nfs::attrib::HashIndex);
NFS_DIAGNOSTIC_CODE(0x00453a20, nfs::attrib::HashIndex);
NFS_BIND_CODE(0x00453ad0, nfs::attrib::FindOwnEntry);
NFS_DIAGNOSTIC_CODE(0x00453ad0, nfs::attrib::FindOwnEntry);
NFS_BIND_CODE(0x00451430, nfs::attrib::NextOccupiedSlot);
NFS_DIAGNOSTIC_CODE(0x00451430, nfs::attrib::NextOccupiedSlot);
NFS_BIND_CODE(0x00454030, nfs::attrib::FindEntry);
NFS_DIAGNOSTIC_CODE(0x00454030, nfs::attrib::FindEntry);
NFS_BIND_CODE(0x00454190, nfs::attrib::GetValuePtrInCollection);
NFS_DIAGNOSTIC_CODE(0x00454190, nfs::attrib::GetValuePtrInCollection);
NFS_BIND_CODE(0x00454810, nfs::attrib::GetValuePtr);
NFS_DIAGNOSTIC_CODE(0x00454810, nfs::attrib::GetValuePtr);
