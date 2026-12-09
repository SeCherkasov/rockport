#include "core/hook.h"
#include "game/world/streaming/streamed_record_ring.h"

// WalkRing, zTrack.obj.

namespace nfs::world {
// 0x00727240, 57 bytes. Walks the ring headed at 0x009AA494 calling the
// visitor (cdecl, two words: node, context) on every node until it
// answers false. Cdecl, bare `ret`.
using Walk727240Fn = bool(void* node, void* context);

void WalkRing_727240(Walk727240Fn* visit, void* context) {
    auto* const end = StreamedRecordRing::Head();
    for (void* node = end->next; node != end;
         node = *static_cast<void**>(node)) {
        if (!visit(node, context)) {
            return;
        }
    }
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00727240, nfs::world::WalkRing_727240);
NFS_DIAGNOSTIC_CODE(0x00727240, nfs::world::WalkRing_727240);
