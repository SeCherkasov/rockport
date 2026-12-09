#include "game/frontend/save/memory_card_dialog_screen.h"
#include "core/original.h"
#include "core/hook.h"

namespace nfs::frontend {
struct MemoryCardQuestionEntries {
    // Preserve the terminal SetText bits without assigning a status meaning.
    static int NFS_THISCALL Error(MemoryCardDialogScreen* screen) {
        return screen->AskCardErrorReply();
    }

    static int NFS_THISCALL Busy(MemoryCardDialogScreen* screen) {
        return screen->AskCardBusyReply();
    }

    static int NFS_THISCALL Delete(MemoryCardDialogScreen* screen) {
        return screen->AskDeleteReply();
    }
};
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00543eb0, nfs::frontend::MemoryCardQuestionEntries::Error);
NFS_DIAGNOSTIC_CODE(0x00543eb0, nfs::frontend::MemoryCardQuestionEntries::Error);
NFS_BIND_CODE(0x00543f30, nfs::frontend::MemoryCardQuestionEntries::Busy);
NFS_DIAGNOSTIC_CODE(0x00543f30, nfs::frontend::MemoryCardQuestionEntries::Busy);
NFS_BIND_CODE(0x00544210, nfs::frontend::MemoryCardQuestionEntries::Delete);
NFS_DIAGNOSTIC_CODE(0x00544210, nfs::frontend::MemoryCardQuestionEntries::Delete);
