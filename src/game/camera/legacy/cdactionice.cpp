#include "game/camera/actions/cd_action_ice.h"
#include "core/hook.h"

namespace nfs::world {
__attribute__((naked,noipa)) void NFS_THISCALL Update_484270(
    [[maybe_unused]] void* self, [[maybe_unused]] void* step) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\t.cfi_adjust_cfa_offset -4\n\tret $4"
        : : [body] "i"(&::nfs::camera::IceUpdateArgument));
}
}
NFS_BIND_CODE(0x00484270, nfs::world::Update_484270);
NFS_DIAGNOSTIC_CODE(0x00484270, nfs::world::Update_484270);
