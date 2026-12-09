#include "game/lua/tables/table_key_lookup.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::lua {
namespace {
// Native generic lookup borrows ESI as key and has one cdecl table word.
Value* __attribute__((naked, noipa)) FindKeyEntry(TableStorage*) {
    asm volatile("push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push 8(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
                 :: "i"(&TableKeyLookup::Find) : "memory");
}
}  // namespace

// Retained linkage only for the unchanged GetTable60E250 client. A tail jump
// adds no frame or argument copy; new clients use TableKeyLookup directly.
void* __attribute__((naked, noipa)) Get_607d80(void*, const void*) {
    asm volatile("jmp %P0" :: "i"(&TableKeyLookup::Lookup) : "memory");
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x00607c40, nfs::lua::FindKeyEntry);
NFS_DIAGNOSTIC_CODE(0x00607c40, nfs::lua::FindKeyEntry);
NFS_BIND_CODE(0x00607cb0, nfs::lua::TableKeyLookup::FindInteger);
NFS_DIAGNOSTIC_CODE(0x00607cb0, nfs::lua::TableKeyLookup::FindInteger);

NFS_BIND_CODE(0x00607d40, nfs::lua::TableKeyLookup::FindString);
NFS_DIAGNOSTIC_CODE(0x00607d40, nfs::lua::TableKeyLookup::FindString);

NFS_BIND_CODE(0x00607d80, nfs::lua::TableKeyLookup::Lookup);
NFS_DIAGNOSTIC_CODE(0x00607d80, nfs::lua::TableKeyLookup::Lookup);
