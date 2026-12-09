#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/file/legacy/file.h"
#include "game/memory/legacy/memory.h"
#include "game/memory/pools/objpool.h"
#include "game/string/string.h"

// RideInfo_DumpForPreset, zWorld.obj.

namespace nfs::sweep19 {
// 0x00748040. Nothing leaves the frame. See the file comment.
void NFS_STDCALL RideInfo_DumpForPreset(unsigned) {}

}  // namespace nfs::sweep19

NFS_BIND_CODE(0x00748040, nfs::sweep19::RideInfo_DumpForPreset);
NFS_DIAGNOSTIC_CODE(0x00748040, nfs::sweep19::RideInfo_DumpForPreset);
