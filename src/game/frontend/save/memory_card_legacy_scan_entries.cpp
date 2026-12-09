#include "game/frontend/save/memory_card.h"
#include "core/original.h"
#include "core/hook.h"

namespace nfs::frontend {
namespace {
void NFS_THISCALL BeginLegacyScan(MemoryCard* card) {
    card->BeginLegacySaveScan();
}
void NFS_THISCALL DetectLegacyFiles(MemoryCard* card) {
    card->DetectLegacySaveFiles();
}
void NFS_THISCALL PublishLegacyStatus(MemoryCard* card) {
    card->PublishLegacySaveStatus();
}
}  // namespace
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005268a0, nfs::frontend::BeginLegacyScan);
NFS_DIAGNOSTIC_CODE(0x005268a0, nfs::frontend::BeginLegacyScan);
NFS_BIND_CODE(0x00518b40, nfs::frontend::DetectLegacyFiles);
NFS_DIAGNOSTIC_CODE(0x00518b40, nfs::frontend::DetectLegacyFiles);
NFS_BIND_CODE(0x00518570, nfs::frontend::PublishLegacyStatus);
NFS_DIAGNOSTIC_CODE(0x00518570, nfs::frontend::PublishLegacyStatus);
