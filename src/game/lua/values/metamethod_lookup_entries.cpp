#include "game/lua/values/metamethod_lookup.h"
#include "core/hook.h"

namespace nfs::lua {
void* __attribute__((naked, noipa)) Find_607e80(void*, void*, int) {
    asm volatile("jmp %P0" :: "i"(&MetamethodLookup::FindEvent) : "memory");
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x00607e80, nfs::lua::Find_607e80);
NFS_DIAGNOSTIC_CODE(0x00607e80, nfs::lua::Find_607e80);
