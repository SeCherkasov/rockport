#include "game/frontend/save/memory_card.h"
#include "core/original.h"
#include "core/hook.h"

namespace nfs::frontend {
namespace {
void NFS_THISCALL PrepareStorage(MemoryCard* card, unsigned) {
    card->PrepareStorageRequest();
}
void NFS_THISCALL ResetCardOperation(MemoryCard* card, unsigned operation) {
    card->ResetOperation(operation);
}
void ResetCardMonitor() {
    MemoryCard::ResetPendingMonitor();
}
}  // namespace
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00518440, nfs::frontend::PrepareStorage);
NFS_DIAGNOSTIC_CODE(0x00518440, nfs::frontend::PrepareStorage);
NFS_BIND_CODE(0x00518100, nfs::frontend::ResetCardOperation);
NFS_DIAGNOSTIC_CODE(0x00518100, nfs::frontend::ResetCardOperation);
NFS_BIND_CODE(0x005637e0, nfs::frontend::ResetCardMonitor);
NFS_DIAGNOSTIC_CODE(0x005637e0, nfs::frontend::ResetCardMonitor);
