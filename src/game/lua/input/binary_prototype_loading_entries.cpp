#include "game/lua/input/binary_prototype_loading.h"
#include "core/hook.h"

namespace nfs::lua {
void* __attribute__((naked, noipa)) LoadFunction_615770(void*, void*) {
    asm volatile("jmp %P0" : : "i"(&BinaryPrototypeLoading::LoadPrototype) : "memory");
}
void* __attribute__((naked, noipa)) Undump_615840(void*, void*, void*) {
    asm volatile("jmp %P0" : : "i"(&BinaryPrototypeLoading::LoadChunk) : "memory");
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x00615770, nfs::lua::LoadFunction_615770);
NFS_DIAGNOSTIC_CODE(0x00615770, nfs::lua::LoadFunction_615770);
NFS_BIND_CODE(0x00615840, nfs::lua::Undump_615840);
NFS_DIAGNOSTIC_CODE(0x00615840, nfs::lua::Undump_615840);
