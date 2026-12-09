#include "game/frontend/save/memory_card_dialog_screen.h"
#include "core/original.h"
#include "core/hook.h"

namespace nfs::frontend {
struct MemoryCardPresentationEntries {
    static unsigned NFS_THISCALL SetText(MemoryCardDialogScreen* screen,
                                         void* text) {
        unsigned reply = screen->SetDialogTextOpaque(text);
        asm volatile("" : "+a"(reply) :: "memory");
        return reply;
    }

    static unsigned ConfirmationIncoming(MemoryCardDialogScreen* screen,
                                         const volatile unsigned* arguments) {
        const unsigned title = arguments[0];
        return screen->ShowConfirmationBorrowed(title, arguments[1]);
    }

    // Native first reads its second formal only after SetTitle returns.
    __attribute__((naked, noipa))
    static unsigned NFS_THISCALL Confirm(MemoryCardDialogScreen*, unsigned,
                                         unsigned) {
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                     "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                     :: "i"(&ConfirmationIncoming) : "memory");
    }
};
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0054fa70, nfs::frontend::MemoryCardPresentationEntries::SetText);
NFS_DIAGNOSTIC_CODE(0x0054fa70, nfs::frontend::MemoryCardPresentationEntries::SetText);
NFS_BIND_CODE(0x00543cc0, nfs::frontend::MemoryCardPresentationEntries::Confirm);
NFS_DIAGNOSTIC_CODE(0x00543cc0, nfs::frontend::MemoryCardPresentationEntries::Confirm);
