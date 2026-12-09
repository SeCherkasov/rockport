#include "game/frontend/save/memory_card_dialog_screen.h"
#include "core/original.h"
#include "core/hook.h"

namespace nfs::frontend {
struct MemoryCardChoiceEntries {
    static unsigned NFS_THISCALL ApplyGroup(MemoryCardDialogScreen* screen,
                                            unsigned index,
                                            unsigned char visible, void* text) {
        unsigned reply = screen->ApplyChoiceGroupOpaque(index, visible, text);
        // Keep the original incoming visibility word intact: no sibling-call
        // normalization into its upper 24 bits. The reply remains opaque.
        asm volatile("" : "+a"(reply) :: "memory");
        return reply;
    }

    static unsigned NFS_THISCALL ResetGroups(MemoryCardDialogScreen* screen) {
        return screen->ResetChoiceGroupsOpaque();
    }

    static void LinesIncoming(MemoryCardDialogScreen* screen,
                              void* const volatile* arguments) {
        screen->SetChoiceLinesBorrowed(arguments[0], arguments[1], arguments[2]);
    }

    // Native holds word3, but reloads word2 after the first group callback.
    __attribute__((naked, noipa))
    static void NFS_THISCALL SetLines(MemoryCardDialogScreen*, void*, void*, void*) {
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                     "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12"
                     :: "i"(&LinesIncoming) : "memory");
    }

    static void ModeIncoming(MemoryCardDialogScreen* screen,
                             void* const volatile* arguments) {
        screen->ApplyDialogModeBorrowed(arguments[0],
            *reinterpret_cast<const volatile unsigned*>(arguments + 1),
            arguments[2], arguments[3], arguments[4]);
    }

    // Every word is first read at its native post-callback point.
    __attribute__((naked, noipa))
    static void NFS_THISCALL ApplyMode(MemoryCardDialogScreen*, void*, unsigned,
                                      void*, void*, void*) {
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                     "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $20"
                     :: "i"(&ModeIncoming) : "memory");
    }
};
}  // namespace nfs::frontend

#define MEMORY_CARD_CHOICE_ENTRY(address, name) \
    NFS_BIND_CODE(address, nfs::frontend::MemoryCardChoiceEntries::name); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::MemoryCardChoiceEntries::name)
MEMORY_CARD_CHOICE_ENTRY(0x00543920, ApplyGroup);
MEMORY_CARD_CHOICE_ENTRY(0x0054f9a0, ResetGroups);
MEMORY_CARD_CHOICE_ENTRY(0x00543af0, SetLines);
MEMORY_CARD_CHOICE_ENTRY(0x0054fb00, ApplyMode);
#undef MEMORY_CARD_CHOICE_ENTRY
