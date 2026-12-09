#include "game/frontend/save/memory_card_main_detail.h"
#include "core/hook.h"

namespace nfs::frontend::memory_card_main_entries {
using Screen = MemoryCardMainScreen;
Screen* NFS_THISCALL Initialize(Screen* screen, void* setup) {
    return screen->Initialize(setup);
}
void NFS_THISCALL Destroy(Screen* screen) {
    screen->Destroy();
}
void NFS_THISCALL AcceptName(Screen* screen, const char* text) {
    screen->AcceptName(text);
}
void NFS_THISCALL ChooseOperation(Screen* screen) {
    screen->ChooseOperation();
}
void NFS_THISCALL Notify(Screen* screen, unsigned message, void* second,
                         unsigned third, unsigned fourth) {
    screen->Notify(message, second, third, fourth);
}
Screen* DeleteIncoming(Screen* screen, const volatile unsigned char* flags) {
    return screen->Delete(flags);
}
// The native scalar delete reads the caller's BYTE only after destruction.
__attribute__((naked, noipa)) Screen* NFS_THISCALL Delete(Screen*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&DeleteIncoming) : "memory");
}
}  // namespace nfs::frontend::memory_card_main_entries

#define MEMORY_CARD_MAIN_ENTRY(address, name) \
    NFS_BIND_CODE(address, nfs::frontend::memory_card_main_entries::name); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::memory_card_main_entries::name)
MEMORY_CARD_MAIN_ENTRY(0x00559cc0, Initialize);
MEMORY_CARD_MAIN_ENTRY(0x00559d10, Delete);
MEMORY_CARD_MAIN_ENTRY(0x00559d30, Destroy);
MEMORY_CARD_MAIN_ENTRY(0x005436f0, AcceptName);
MEMORY_CARD_MAIN_ENTRY(0x00563e90, ChooseOperation);
MEMORY_CARD_MAIN_ENTRY(0x00564630, Notify);
#undef MEMORY_CARD_MAIN_ENTRY
