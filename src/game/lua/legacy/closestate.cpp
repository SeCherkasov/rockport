#include "game/lua/memory/state_teardown.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::lua {

// 0x006155F0: the original state is carried in ESI, with no stack words.
void __attribute__((naked, noipa)) CloseState_6155f0() {
    asm volatile("push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t"
                 ".cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&StateTeardown::Destroy) : "memory");
}

}  // namespace nfs::lua

NFS_BIND_CODE(0x006155f0, nfs::lua::CloseState_6155f0);
NFS_DIAGNOSTIC_CODE(0x006155f0, nfs::lua::CloseState_6155f0);
