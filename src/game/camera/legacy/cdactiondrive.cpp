#include "game/camera/actions/cd_action_drive.h"
#include "core/hook.h"
namespace nfs::camera {
__attribute__((naked,noipa)) void NFS_THISCALL Update_472740([[maybe_unused]] void* self, [[maybe_unused]] float dt) {
    asm volatile(
        "leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\t.cfi_adjust_cfa_offset -4\n\tret $4"
        : : [body] "i"(&DriveUpdateArguments));
}
}
NFS_BIND_CODE(0x00472740, nfs::camera::Update_472740);
NFS_DIAGNOSTIC_CODE(0x00472740, nfs::camera::Update_472740);
