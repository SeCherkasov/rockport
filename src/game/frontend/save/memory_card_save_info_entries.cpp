#include "game/frontend/save/memory_card_imp.h"
#include "core/original.h"
#include "core/hook.h"

namespace nfs::frontend {
struct MemoryCardSaveInfoEntries {
    static MemoryCardSaveInfo* NFS_THISCALL Initialize(MemoryCardSaveInfo* record) {
        return record->Initialize();
    }
    // Native 7F3EC8 explicitly clears all of EAX; the public Reset is void.
    static unsigned NFS_THISCALL Reset(MemoryCardSaveInfo* record) {
        record->Reset();
        return 0;
    }
};
}  // namespace nfs::frontend
NFS_BIND_CODE(0x007f3f23, nfs::frontend::MemoryCardSaveInfoEntries::Initialize);
NFS_DIAGNOSTIC_CODE(0x007f3f23, nfs::frontend::MemoryCardSaveInfoEntries::Initialize);
NFS_BIND_CODE(0x007f3ec3, nfs::frontend::MemoryCardSaveInfoEntries::Reset);
NFS_DIAGNOSTIC_CODE(0x007f3ec3, nfs::frontend::MemoryCardSaveInfoEntries::Reset);
