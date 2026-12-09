#include "game/frontend/save/memory_card_boot_detail.h"
#include "core/hook.h"

namespace nfs::frontend::memory_card_boot_entries {
using Screen = MemoryCardBootScreen;
Screen* NFS_THISCALL Initialize(Screen* screen, void* setup) {
    return screen->Initialize(setup);
}
void NFS_THISCALL Destroy(Screen* screen) {
    screen->Destroy();
}
void NFS_THISCALL Notify(Screen* screen, unsigned message, void* second,
                         unsigned third, unsigned fourth) {
    screen->Notify(message, second, third, fourth);
}
Screen* DeleteIncoming(Screen* screen, const volatile unsigned char* flags) {
    return screen->Delete(flags);
}
Screen* CreateIncoming(const volatile unsigned* setup) {
    return Screen::Create(*setup);
}
// Both native fronts borrow the caller's actual storage for the late read.
__attribute__((naked, noipa)) Screen* NFS_THISCALL Delete(Screen*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&DeleteIncoming) : "memory");
}
__attribute__((naked, noipa)) Screen* Create(void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&CreateIncoming) : "memory");
}
}  // namespace nfs::frontend::memory_card_boot_entries

#define MEMORY_CARD_BOOT_ENTRY(address, name) \
    NFS_BIND_CODE(address, nfs::frontend::memory_card_boot_entries::name); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::memory_card_boot_entries::name)
MEMORY_CARD_BOOT_ENTRY(0x00559ba0, Initialize);
MEMORY_CARD_BOOT_ENTRY(0x00559bf0, Delete);
MEMORY_CARD_BOOT_ENTRY(0x00559c10, Destroy);
MEMORY_CARD_BOOT_ENTRY(0x00559c20, Create);
MEMORY_CARD_BOOT_ENTRY(0x005644f0, Notify);
#undef MEMORY_CARD_BOOT_ENTRY
