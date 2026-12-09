#include "game/file/archives/model_resource_collection.h"
#include "core/hook.h"

namespace nfs::sweep19 {
// Preserve existing callers' physical argument cells at the named boundary.
__attribute__((naked, noinline)) int NFS_THISCALL GatherRecordKeys_753250(void*, void*, void**, int) {
    asm volatile("jmp %P0" :: "i"(&file::ModelResourceCollection::AppendLoadedAddresses));
}
}  // namespace nfs::sweep19

NFS_BIND_CODE(0x00753250, nfs::sweep19::GatherRecordKeys_753250);
NFS_DIAGNOSTIC_CODE(0x00753250, nfs::sweep19::GatherRecordKeys_753250);
