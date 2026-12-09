#include "game/frontend/garage/main_screen.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend::garage_main_lifetime_entries {
unsigned NFS_THISCALL __attribute__((noipa, force_align_arg_pointer)) Destroy(void* self) {
    return static_cast<GarageMainScreen*>(self)->Destroy();
}
GarageMainScreen* __attribute__((noipa, force_align_arg_pointer)) DeleteBody(
        GarageMainScreen* self, volatile unsigned char* flags) {
    return self->Delete(*flags);
}
GarageMainScreen* NFS_THISCALL __attribute__((naked)) Delete(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&DeleteBody) : "eax", "ecx", "edx", "memory", "cc");
}
}  // namespace nfs::frontend::garage_main_lifetime_entries
NFS_BIND_CODE(0x007a9300, nfs::frontend::garage_main_lifetime_entries::Destroy);
NFS_DIAGNOSTIC_CODE(0x007a9300, nfs::frontend::garage_main_lifetime_entries::Destroy);
NFS_BIND_CODE(0x007b40c0, nfs::frontend::garage_main_lifetime_entries::Delete);
NFS_DIAGNOSTIC_CODE(0x007b40c0, nfs::frontend::garage_main_lifetime_entries::Delete);
