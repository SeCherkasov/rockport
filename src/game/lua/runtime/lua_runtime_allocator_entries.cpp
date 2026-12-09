#include "game/lua/runtime/lua_runtime.h"

#include "core/hook.h"

namespace nfs::lua {
void* NFS_THISCALL Allocate_61d5d0(void* self, unsigned bytes) {
    return static_cast<LuaRuntime*>(self)->Allocate(bytes);
}
void NFS_THISCALL Release_61d6d0(void* self, void* block, unsigned bytes) {
    static_cast<LuaRuntime*>(self)->Release(block, bytes);
}
void* NFS_THISCALL Reallocate_61d780(void* self, void*, void* block,
                                  unsigned before, unsigned after, unsigned) {
    return static_cast<LuaRuntime*>(self)->Reallocate(block, before, after);
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x0061d5d0, nfs::lua::Allocate_61d5d0);
NFS_DIAGNOSTIC_CODE(0x0061d5d0, nfs::lua::Allocate_61d5d0);
NFS_BIND_CODE(0x0061d6d0, nfs::lua::Release_61d6d0);
NFS_DIAGNOSTIC_CODE(0x0061d6d0, nfs::lua::Release_61d6d0);
NFS_BIND_CODE(0x0061d780, nfs::lua::Reallocate_61d780);
NFS_DIAGNOSTIC_CODE(0x0061d780, nfs::lua::Reallocate_61d780);
