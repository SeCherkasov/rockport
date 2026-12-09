#include "core/hook.h"
#include "game/file/archives/stream_pack_entry_residency.h"

namespace {

NFS_BIND_CODE(0x00501800, nfs::file::StreamPackEntryResidency::ReleaseSolidReferences);
NFS_DIAGNOSTIC_CODE(0x00501800, nfs::file::StreamPackEntryResidency::ReleaseSolidReferences);

}  // namespace
