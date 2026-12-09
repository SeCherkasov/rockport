#include "game/lua/library/numeric_arguments.h"
#include "core/hook.h"

namespace nfs::lua {
float __attribute__((naked, noipa)) CheckNumber_619480(void*, int) {
    asm volatile("jmp %P0" : : "i"(&NumericArguments::Check) : "memory");
}
float __attribute__((naked, noipa)) OptNumber_6194e0(void*, int, float) {
    asm volatile("jmp %P0" : : "i"(&NumericArguments::Optional) : "memory");
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x00619480, nfs::lua::CheckNumber_619480);
NFS_DIAGNOSTIC_CODE(0x00619480, nfs::lua::CheckNumber_619480);
NFS_BIND_CODE(0x006194e0, nfs::lua::OptNumber_6194e0);
NFS_DIAGNOSTIC_CODE(0x006194e0, nfs::lua::OptNumber_6194e0);
