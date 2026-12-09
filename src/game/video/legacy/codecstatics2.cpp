#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/runtime/exit_registry.h"
#include "game/video/original_data/objects.h"

// One more teardown of the codec statics; belongs next to
// video/codecstatics.cpp (0x0088F26D). 0x00909E50/0x00909E60 are written
// by the codec code at 0x007F9F11 (video/codecs.cpp neighbourhood); the
// teardown is registered with atexit at 0x0088DEDF.

namespace nfs::video {

// 0x0088F278, 11 bytes. The table 0x00894238 into the first word of
// 0x00909E60. Cdecl, bare `ret`.
void ResetCodecTable() {
    ::nfs::StoreWordAt(NFS_AT(data_00909E60), NFS_AT(rdata_00894238));
}

int RegisterCodecTableReset() {
    return runtime::ExitRegistry::RegisterAtExit(&ResetCodecTable);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x0088f278, nfs::video::ResetCodecTable);
NFS_DIAGNOSTIC_CODE(0x0088f278, nfs::video::ResetCodecTable);
NFS_BIND_CODE(0x0088dedf, nfs::video::RegisterCodecTableReset);
NFS_DIAGNOSTIC_CODE(0x0088dedf, nfs::video::RegisterCodecTableReset);
