#include "game/frontend/customization/customization_mode_screen.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend::customization_mode_entries {
using Screen = CustomizationModeScreen;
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
void NFS_THISCALL BuildChoices(Screen* self) {
    self->BuildChoices();
}
void NFS_THISCALL RefreshLabels(Screen* self) {
    self->RefreshLabels();
}
}  // namespace nfs::frontend::customization_mode_entries

#define CUSTOMIZATION_MODE_ENTRY(address, name) \
    NFS_BIND_CODE(address, nfs::frontend::customization_mode_entries::name); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::customization_mode_entries::name)
CUSTOMIZATION_MODE_ENTRY(0x007ba3f0, Initialize);
CUSTOMIZATION_MODE_ENTRY(0x007ba490, Destroy);
CUSTOMIZATION_MODE_ENTRY(0x007ba470, Delete);
CUSTOMIZATION_MODE_ENTRY(0x007aa730, BuildChoices);
CUSTOMIZATION_MODE_ENTRY(0x007a2de0, RefreshLabels);
CUSTOMIZATION_MODE_ENTRY(0x007a2e20, Notify);
#undef CUSTOMIZATION_MODE_ENTRY
