#include "game/lua/state/metamethod_registry.h"
#include "core/hook.h"

namespace nfs::lua {
void __attribute__((naked, noipa)) InitTagMethods_6141c0(void*) {
    asm volatile("jmp %P0" :: "i"(&MetamethodRegistry::InitializeEventNames) : "memory");
}
void* __attribute__((naked, noipa)) Find_607e50(void*, int, void*) {
    asm volatile("jmp %P0" :: "i"(&MetamethodRegistry::LookupCached) : "memory");
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x006141c0, nfs::lua::InitTagMethods_6141c0);
NFS_DIAGNOSTIC_CODE(0x006141c0, nfs::lua::InitTagMethods_6141c0);
NFS_BIND_CODE(0x00607e50, nfs::lua::Find_607e50);
NFS_DIAGNOSTIC_CODE(0x00607e50, nfs::lua::Find_607e50);
