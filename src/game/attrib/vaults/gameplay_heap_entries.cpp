#include "game/attrib/vaults/gameplay_manager.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::race {

unsigned NFS_THISCALL FindShifted_5dd930(void* self, unsigned raw) {
    return static_cast<attrib::GameplayManager*>(self)->LookupEntry(raw);
}

void NFS_THISCALL CompactHeapBlocks_5f5d40(void* self) {
    static_cast<attrib::GameplayManager*>(self)->CompactHeapBlocks();
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005dd930, nfs::race::FindShifted_5dd930);
NFS_DIAGNOSTIC_CODE(0x005dd930, nfs::race::FindShifted_5dd930);
NFS_BIND_CODE(0x005f5d40, nfs::race::CompactHeapBlocks_5f5d40);
NFS_DIAGNOSTIC_CODE(0x005f5d40, nfs::race::CompactHeapBlocks_5f5d40);
