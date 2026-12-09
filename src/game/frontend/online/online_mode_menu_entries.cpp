#include "game/frontend/online/online_mode_menu_screen.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend::online_mode_menu_entries {
using Screen = OnlineModeMenuScreen;
Screen* NFS_THISCALL Initialize(Screen* self, void* setup) {
    return self->Initialize(setup);
}
void NFS_THISCALL Destroy(Screen* self) {
    self->Destroy();
}
Screen* DeleteIncoming(Screen* self, const volatile unsigned char* flags) {
    return self->Delete(flags);
}
void NotifyIncoming(Screen* self, volatile unsigned* arguments) {
    self->HandleMessage(arguments);
}
// Preserve the true flags byte and the four writable native tail-packet words.
__attribute__((naked, noipa)) Screen* NFS_THISCALL Delete(Screen*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&DeleteIncoming) : "memory");
}
__attribute__((naked, noipa)) void NFS_THISCALL Notify(Screen*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $16"
                 :: "i"(&NotifyIncoming) : "memory");
}
void NFS_THISCALL BuildOptions(Screen* self) {
    self->BuildOptions();
}
void NFS_THISCALL RefreshLabels(Screen* self) {
    self->RefreshLabels();
}
}  // namespace nfs::frontend::online_mode_menu_entries

#define ONLINE_MODE_ENTRY(address, name) \
    NFS_BIND_CODE(address, nfs::frontend::online_mode_menu_entries::name); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::online_mode_menu_entries::name)
ONLINE_MODE_ENTRY(0x007ba4a0, Initialize);
ONLINE_MODE_ENTRY(0x007ba520, Destroy);
ONLINE_MODE_ENTRY(0x007ba500, Delete);
ONLINE_MODE_ENTRY(0x007aa900, BuildOptions);
ONLINE_MODE_ENTRY(0x007a2f20, RefreshLabels);
ONLINE_MODE_ENTRY(0x007a2f80, Notify);
#undef ONLINE_MODE_ENTRY
