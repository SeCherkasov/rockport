#include "game/lua/libraries/library_tables.h"
#include "core/hook.h"

namespace nfs::lua {
int __attribute__((naked, noipa)) NewMetatable_615970(void*, const char*) {
    asm volatile("jmp %P0" : : "i"(&LibraryTables::CreateMetatable) : "memory");
}
unsigned char* __attribute__((naked, noipa)) NewSelfIndexed_618970(void*, const char*) {
    asm volatile("jmp %P0" : : "i"(&LibraryTables::EnsureSelfIndexed) : "memory");
}
void __attribute__((naked, noipa)) EnsureGlobalTable_618a40(void*, const char*) {
    asm volatile("jmp %P0" : : "i"(&LibraryTables::EnsureNamespace) : "memory");
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x00615970, nfs::lua::NewMetatable_615970);
NFS_DIAGNOSTIC_CODE(0x00615970, nfs::lua::NewMetatable_615970);
NFS_BIND_CODE(0x00618970, nfs::lua::NewSelfIndexed_618970);
NFS_DIAGNOSTIC_CODE(0x00618970, nfs::lua::NewSelfIndexed_618970);
NFS_BIND_CODE(0x00618a40, nfs::lua::EnsureGlobalTable_618a40);
NFS_DIAGNOSTIC_CODE(0x00618a40, nfs::lua::EnsureGlobalTable_618a40);
