#include "game/frontend/save/memory_card_keyboard_screen.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend::memory_card_keyboard_entries {
using Screen = MemoryCardKeyboardScreen;
Screen* NFS_THISCALL Initialize(Screen* screen, void* setup) {
    return screen->Initialize(setup);
}
void NFS_THISCALL Setup(Screen* screen) {
    screen->Setup();
}
void NFS_THISCALL ShowKeyboard(Screen* screen) {
    screen->ShowKeyboard();
}
void NFS_THISCALL Abort(Screen* screen) {
    screen->Abort();
}
void NotifyIncoming(Screen* screen, volatile unsigned* arguments) {
    screen->Notify(arguments);
}
// The forwarding arm replaces actual native formals; a copied packet is invalid.
__attribute__((naked, noipa)) void NFS_THISCALL Notify(Screen*, unsigned, void*,
                                                     unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $16"
                 :: "i"(&NotifyIncoming) : "memory");
}
}  // namespace nfs::frontend::memory_card_keyboard_entries

#define MEMORY_CARD_KEYBOARD_ENTRY(address, name) \
    NFS_BIND_CODE(address, nfs::frontend::memory_card_keyboard_entries::name); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::memory_card_keyboard_entries::name)
MEMORY_CARD_KEYBOARD_ENTRY(0x005273d0, Initialize);
MEMORY_CARD_KEYBOARD_ENTRY(0x00527510, ShowKeyboard);
MEMORY_CARD_KEYBOARD_ENTRY(0x005275b0, Notify);
MEMORY_CARD_KEYBOARD_ENTRY(0x005437a0, Setup);
MEMORY_CARD_KEYBOARD_ENTRY(0x00517bd0, Abort);
#undef MEMORY_CARD_KEYBOARD_ENTRY
