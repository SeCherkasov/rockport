#include "game/lua/runtime/lua_runtime.h"

#include "core/hook.h"

namespace nfs::lua {
void NFS_THISCALL ReleaseResetSnapshotEntry(LuaRuntime* self) {
    self->ReleaseResetSnapshot();
}
void NFS_THISCALL RetainRuntime_603cf0(void* self) {
    static_cast<LuaRuntime*>(self)->Retain();
}
unsigned NFS_THISCALL ReleaseReferenceEntry(LuaRuntime* self) {
    return self->ReleaseReference();
}
void* NFS_THISCALL Construct_61f3b0(void* self, unsigned bytes) {
    return static_cast<LuaRuntime*>(self)->Initialize(bytes);
}
void NFS_THISCALL Open_61d250(void* self) { static_cast<LuaRuntime*>(self)->OpenInterpreter(); }
void NFS_THISCALL Clear_611190(void* self) { static_cast<LuaRuntime*>(self)->ClearExternalBlocks(); }
void NFS_THISCALL TakeResetSnapshotEntry(LuaRuntime* self) { self->TakeResetSnapshot(); }
unsigned NFS_THISCALL RestoreResetSnapshotEntry(LuaRuntime* self) { return self->RestoreResetSnapshot(); }
void NFS_THISCALL Destroy_61e5e0(void* self) { static_cast<LuaRuntime*>(self)->Destroy(); }
void* NFS_THISCALL Delete_61e6f0(void* self, unsigned flags) {
    return LuaRuntime::Delete(static_cast<LuaRuntime*>(self), flags);
}
void InitRuntime_61f490(unsigned bytes) { LuaRuntime::InitializeGlobal(bytes); }
void ShutdownRuntime_61f4f0() { LuaRuntime::ShutdownGlobal(); }
}
NFS_BIND_CODE(0x00603cc0, nfs::lua::ReleaseResetSnapshotEntry);
NFS_DIAGNOSTIC_CODE(0x00603cc0, nfs::lua::ReleaseResetSnapshotEntry);
NFS_BIND_CODE(0x00603cf0, nfs::lua::RetainRuntime_603cf0);
NFS_DIAGNOSTIC_CODE(0x00603cf0, nfs::lua::RetainRuntime_603cf0);
NFS_BIND_CODE(0x00613710, nfs::lua::ReleaseReferenceEntry);
NFS_DIAGNOSTIC_CODE(0x00613710, nfs::lua::ReleaseReferenceEntry);
NFS_BIND_CODE(0x0061f3b0, nfs::lua::Construct_61f3b0);
NFS_DIAGNOSTIC_CODE(0x0061f3b0, nfs::lua::Construct_61f3b0);
NFS_BIND_CODE(0x0061d250, nfs::lua::Open_61d250);
NFS_DIAGNOSTIC_CODE(0x0061d250, nfs::lua::Open_61d250);
NFS_BIND_CODE(0x00611190, nfs::lua::Clear_611190);
NFS_DIAGNOSTIC_CODE(0x00611190, nfs::lua::Clear_611190);
NFS_BIND_CODE(0x00609f20, nfs::lua::TakeResetSnapshotEntry);
NFS_DIAGNOSTIC_CODE(0x00609f20, nfs::lua::TakeResetSnapshotEntry);
NFS_BIND_CODE(0x00612e80, nfs::lua::RestoreResetSnapshotEntry);
NFS_DIAGNOSTIC_CODE(0x00612e80, nfs::lua::RestoreResetSnapshotEntry);
NFS_BIND_CODE(0x0061e5e0, nfs::lua::Destroy_61e5e0);
NFS_DIAGNOSTIC_CODE(0x0061e5e0, nfs::lua::Destroy_61e5e0);
NFS_BIND_CODE(0x0061e6f0, nfs::lua::Delete_61e6f0);
NFS_DIAGNOSTIC_CODE(0x0061e6f0, nfs::lua::Delete_61e6f0);
NFS_BIND_CODE(0x0061f490, nfs::lua::InitRuntime_61f490);
NFS_DIAGNOSTIC_CODE(0x0061f490, nfs::lua::InitRuntime_61f490);
NFS_BIND_CODE(0x0061f4f0, nfs::lua::ShutdownRuntime_61f4f0);
NFS_DIAGNOSTIC_CODE(0x0061f4f0, nfs::lua::ShutdownRuntime_61f4f0);
