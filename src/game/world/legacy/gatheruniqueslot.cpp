#include "game/file/archives/model_resource_collection.h"
#include "core/hook.h"

namespace nfs::world {
// Preserve existing callers' physical argument cells at the named boundary.
__attribute__((naked, noinline)) int NFS_THISCALL GatherUniqueSlotItems_752b60(void*, void**, int) {
    asm volatile("jmp %P0" :: "i"(&file::ModelResourceCollection::CollectUnique));
}
}  // namespace nfs::world

NFS_BIND_CODE(0x00752b60, nfs::world::GatherUniqueSlotItems_752b60);
NFS_DIAGNOSTIC_CODE(0x00752b60, nfs::world::GatherUniqueSlotItems_752b60);
