#include "game/net/sessions/session_record_lookup.h"

#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
void* Lookup_837690(void* self, void* key);

namespace {
template <class T>
volatile T& ReadCell(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
}  // namespace

void* NFS_THISCALL SessionRecordLookup::FindByKey(void*, const void*) {
    // Borrow the original key cell without loading it before the two gates.
    asm volatile(
        "lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[find]\n\t"
        "add $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\t"
        "ret $4"
        :: [find] "i" (&FindBorrowed) : "eax", "ecx", "edx", "memory", "cc");
}

void* SessionRecordLookup::FindBorrowed(void* holder, const void* const volatile* key) {
    void* const link = ReadCell<void*>(holder, 0xf8);
    if (link == nullptr) {
        return nullptr;
    }

    void* const state = *reinterpret_cast<void* const volatile*>(NFS_AT(bss_0091CF90));
    if (ReadCell<int>(state, 0x19c) < 2) {
        return nullptr;
    }
    return Lookup_837690(link, const_cast<void*>(*key));
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0078c790, nfs::net::SessionRecordLookup::FindByKey);
NFS_DIAGNOSTIC_CODE(0x0078c790, nfs::net::SessionRecordLookup::FindByKey);
