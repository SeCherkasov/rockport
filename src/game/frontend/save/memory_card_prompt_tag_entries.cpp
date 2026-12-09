#include "game/frontend/save/memory_card_dialog_screen.h"
#include "core/original.h"
#include "core/hook.h"

namespace nfs::frontend {
struct MemoryCardPromptTagEntries {
    // Native holds its one incoming word through both record callbacks.
    static void* NFS_THISCALL Retag(MemoryCardDialogScreen* screen, unsigned tag) {
        return screen->SetPromptTagReply(tag);
    }
};
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00543db0, nfs::frontend::MemoryCardPromptTagEntries::Retag);
NFS_DIAGNOSTIC_CODE(0x00543db0, nfs::frontend::MemoryCardPromptTagEntries::Retag);
