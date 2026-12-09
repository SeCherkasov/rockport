#include "game/render/resources/keyed_render_records.h"
#include "core/hook.h"

// MatchAndClear, zEcstasy.obj.

namespace nfs::file {
// 0x00504330: cdecl chunk unloader, full EAX tag acceptance and bare ret.
int MatchAndClear_504330(const unsigned* tag) {
    return render::KeyedRenderRecords::UnloadChunk(
        reinterpret_cast<const render::KeyedRenderRecordChunk*>(tag));
}

}  // namespace nfs::file

NFS_BIND_CODE(0x00504330, nfs::file::MatchAndClear_504330);
NFS_DIAGNOSTIC_CODE(0x00504330, nfs::file::MatchAndClear_504330);
