#include "game/frontend/screens/screen_stack.h"
#include "core/hook.h"

namespace nfs::frontend::screen_stack_entries {
unsigned __attribute__((noipa, force_align_arg_pointer)) PushBody(ScreenPackageStack* self, volatile unsigned* cells) {
    return self->OpenBorrowed(ScreenPackageStack::OpenKind::Push, {cells});
}
unsigned __attribute__((noipa, force_align_arg_pointer)) SwitchBody(ScreenPackageStack* self, volatile unsigned* cells) {
    return self->OpenBorrowed(ScreenPackageStack::OpenKind::Switch, {cells});
}
unsigned __attribute__((noipa, force_align_arg_pointer)) PopBody(ScreenPackageStack* self, volatile unsigned* count) {
    return self->PopBorrowed(count);
}
#define SCREEN_STACK_ENTRY(name, body, signature, cleanup) \
unsigned NFS_THISCALL __attribute__((naked, noipa)) name signature { \
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t" \
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $" cleanup \
                 : : "i"(&body) : "eax", "memory"); \
}
SCREEN_STACK_ENTRY(Push, PushBody, (void*, const void*, void*, void*, unsigned), "16")
SCREEN_STACK_ENTRY(Switch, SwitchBody, (void*, const void*, void*, void*, unsigned), "16")
SCREEN_STACK_ENTRY(Pop, PopBody, (void*, int), "4")
#undef SCREEN_STACK_ENTRY
}
NFS_BIND_CODE(0x005257f0, nfs::frontend::screen_stack_entries::Push);
NFS_DIAGNOSTIC_CODE(0x005257f0, nfs::frontend::screen_stack_entries::Push);
NFS_BIND_CODE(0x00525940, nfs::frontend::screen_stack_entries::Switch);
NFS_DIAGNOSTIC_CODE(0x00525940, nfs::frontend::screen_stack_entries::Switch);
NFS_BIND_CODE(0x005258b0, nfs::frontend::screen_stack_entries::Pop);
NFS_DIAGNOSTIC_CODE(0x005258b0, nfs::frontend::screen_stack_entries::Pop);
