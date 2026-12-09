#include "game/lua/input/binary_prototype_names.h"
#include "core/hook.h"

namespace nfs::lua {
void* __attribute__((naked, noipa)) LoadString_614510() {
    // The legacy entry carries its only input in EBX and returns a full pointer.
    asm volatile("push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&BinaryPrototypeNames::ReadString) : "memory");
}
void __attribute__((naked, noipa)) LoadUpvalues_614770(void*, void*) {
    asm volatile("jmp %P0" : : "i"(&BinaryPrototypeNames::ReadUpvalues) : "memory");
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x00614510, nfs::lua::LoadString_614510);
NFS_DIAGNOSTIC_CODE(0x00614510, nfs::lua::LoadString_614510);
NFS_BIND_CODE(0x00614770, nfs::lua::LoadUpvalues_614770);
NFS_DIAGNOSTIC_CODE(0x00614770, nfs::lua::LoadUpvalues_614770);
