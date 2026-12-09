#include "game/file/archives/model_resource_collection.h"
#include "core/hook.h"

namespace nfs::world {
// Preserve existing callers' physical argument cells at the named boundary.
__attribute__((naked, noinline)) int GatherModelHashes(void*, void**, int, int, int, int) {
    asm volatile("jmp %P0" :: "i"(&file::ModelResourceCollection::AppendKinds));
}
}  // namespace nfs::world

NFS_BIND_CODE(0x00752a90, nfs::world::GatherModelHashes);
NFS_DIAGNOSTIC_CODE(0x00752a90, nfs::world::GatherModelHashes);
