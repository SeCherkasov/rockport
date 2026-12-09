#include "game/lua/values/object_access.h"
#include "core/hook.h"

namespace nfs::lua {

void* __attribute__((naked, noipa)) Get_605d20(void*, int) {
    asm volatile("jmp %P0" :: "i"(&ObjectAccess::NativeFunction) : "memory");
}

void* __attribute__((naked, noipa)) Get_605d60(void*, int) {
    asm volatile("jmp %P0" :: "i"(&ObjectAccess::UserDataPointer) : "memory");
}

unsigned __attribute__((naked, noipa)) Get_605db0(void*, int) {
    asm volatile("jmp %P0" :: "i"(&ObjectAccess::UserDataSize) : "memory");
}

void* __attribute__((naked, noipa)) Get_605e00(void*, int) {
    asm volatile("jmp %P0" :: "i"(&ObjectAccess::Thread) : "memory");
}

void* __attribute__((naked, noipa)) Get_605e40(void*, int) {
    asm volatile("jmp %P0" :: "i"(&ObjectAccess::Identity) : "memory");
}

}  // namespace nfs::lua

NFS_BIND_CODE(0x00605d20, nfs::lua::Get_605d20);
NFS_DIAGNOSTIC_CODE(0x00605d20, nfs::lua::Get_605d20);
NFS_BIND_CODE(0x00605d60, nfs::lua::Get_605d60);
NFS_DIAGNOSTIC_CODE(0x00605d60, nfs::lua::Get_605d60);
NFS_BIND_CODE(0x00605db0, nfs::lua::Get_605db0);
NFS_DIAGNOSTIC_CODE(0x00605db0, nfs::lua::Get_605db0);
NFS_BIND_CODE(0x00605e00, nfs::lua::Get_605e00);
NFS_DIAGNOSTIC_CODE(0x00605e00, nfs::lua::Get_605e00);
NFS_BIND_CODE(0x00605e40, nfs::lua::Get_605e40);
NFS_DIAGNOSTIC_CODE(0x00605e40, nfs::lua::Get_605e40);
