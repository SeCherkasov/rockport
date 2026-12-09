#include "game/frontend/save/memory_card_dialog_screen.h"
#include "core/original.h"
#include "core/hook.h"
namespace nfs::frontend::memory_card_dialog_entries {
using Screen = MemoryCardDialogScreen;
void ShowOKIncoming(Screen* screen, unsigned message, const volatile unsigned* flags) {
    screen->ShowOKBorrowed(message, *flags);
}
// ShowOK reads the actual second word only after SetTitle returns.
__attribute__((naked, noipa)) void NFS_THISCALL ShowOK(Screen*, unsigned, unsigned) {
    asm volatile("lea 8(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push 8(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret $8"
                 :: "i"(&ShowOKIncoming) : "memory");
}

void NFS_THISCALL ShowOverwritePrompt(Screen* screen) {
    screen->ShowOverwritePrompt();
}

void NFS_THISCALL DismissPendingScreen(Screen* screen) {
    screen->DismissPendingScreen();
}

void NFS_THISCALL Setup(Screen* screen) {
    screen->Setup();
}

void NFS_THISCALL ShowKeyboard(Screen* screen) {
    screen->ShowKeyboard();
}

void NFS_THISCALL TranslateButton(Screen* screen, void* message) {
    screen->TranslateButton(message);
}

void NFS_THISCALL CompleteExit(Screen* screen) {
    screen->CompleteExit();
}

void NFS_THISCALL StepCardOperation(Screen* screen) {
    screen->StepCardOperation();
}

void NFS_THISCALL FinishCardOperation(Screen* screen) {
    screen->FinishCardOperation();
}

void NFS_THISCALL ClearCardPane(Screen* screen) {
    screen->ClearCardPane();
}

void NFS_THISCALL HandlePendingAction(Screen* screen, unsigned, void* payload,
                                     unsigned, unsigned, unsigned char cancelled) {
    screen->HandlePendingAction(payload, cancelled);
}

void DispatchStateIncoming(Screen* screen, volatile unsigned* requestedState) {
    screen->DispatchStateBorrowed(*requestedState);
}

// State 12 publishes zero into the original incoming word before BeginRun.
__attribute__((naked, noipa)) void NFS_THISCALL DispatchState(Screen*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&DispatchStateIncoming) : "memory");
}

void NotifyIncoming(Screen* screen, volatile unsigned* arguments) {
    screen->NotifyBorrowed(arguments);
}
// The close arm rewrites all four original formals before opening the next screen.
__attribute__((naked, noipa)) void NFS_THISCALL Notify(Screen*, unsigned, void*, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $16"
                 :: "i"(&NotifyIncoming) : "memory");
}
}
#define MEMORY_CARD_DIALOG_ENTRY(address, name) \
    NFS_BIND_CODE(address, nfs::frontend::memory_card_dialog_entries::name); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::memory_card_dialog_entries::name)
MEMORY_CARD_DIALOG_ENTRY(0x00543be0, ShowOK);
MEMORY_CARD_DIALOG_ENTRY(0x00543e40, ShowOverwritePrompt);
MEMORY_CARD_DIALOG_ENTRY(0x00527890, DismissPendingScreen);
MEMORY_CARD_DIALOG_ENTRY(0x005442d0, Setup);
MEMORY_CARD_DIALOG_ENTRY(0x00544310, ShowKeyboard);
MEMORY_CARD_DIALOG_ENTRY(0x00564070, Notify);
MEMORY_CARD_DIALOG_ENTRY(0x005195d0, TranslateButton);
MEMORY_CARD_DIALOG_ENTRY(0x00562ff0, CompleteExit);
MEMORY_CARD_DIALOG_ENTRY(0x00544370, DispatchState);
MEMORY_CARD_DIALOG_ENTRY(0x00563380, HandlePendingAction);
MEMORY_CARD_DIALOG_ENTRY(0x00562c30, StepCardOperation);
MEMORY_CARD_DIALOG_ENTRY(0x00544510, FinishCardOperation);
MEMORY_CARD_DIALOG_ENTRY(0x00559d60, ClearCardPane);
#undef MEMORY_CARD_DIALOG_ENTRY
