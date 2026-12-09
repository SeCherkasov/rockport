#include "game/frontend/save/memory_card.h"
#include "core/original.h"
#include "core/hook.h"

namespace nfs::frontend {
namespace {
void NFS_THISCALL ShowAutosave(MemoryCard* card) {
    card->ShowAutoSaveIcon();
}
void NFS_THISCALL FinishAutosave(MemoryCard* card) {
    card->FinishAutoSaveIcon();
}
bool NFS_THISCALL AutosaveVisible(MemoryCard* card) {
    return card->IsAutoSaveIconVisible();
}
}  // namespace
}  // namespace nfs::frontend
NFS_BIND_CODE(0x00518c50, nfs::frontend::ShowAutosave);
NFS_DIAGNOSTIC_CODE(0x00518c50, nfs::frontend::ShowAutosave);
NFS_BIND_CODE(0x00518df0, nfs::frontend::FinishAutosave);
NFS_DIAGNOSTIC_CODE(0x00518df0, nfs::frontend::FinishAutosave);
NFS_BIND_CODE(0x00526a20, nfs::frontend::AutosaveVisible);
NFS_DIAGNOSTIC_CODE(0x00526a20, nfs::frontend::AutosaveVisible);
