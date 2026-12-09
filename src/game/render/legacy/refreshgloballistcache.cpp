#include "game/world/original_data/world_object_slots.h"
#include "core/field.h"
#include "game/render/scene/render_frame_stamp.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// RefreshGlobalListCache, zWorld.obj.

namespace nfs::sweep03 {
// 0x00744850: caches a global, then -- once three unrelated flags all hold --
// walks a second global's list end to end without reading anything out of
// it. The walk has no side effect the compiler can see either, so it is
// short-circuited here exactly the way the shapes files fold a proven no-op.
void RefreshGlobalListCache() {
    void* value = reinterpret_cast<void*>(::nfs::render::RenderFrameStamp());
    if (*reinterpret_cast<void**>(NFS_AT_INT(bss_009B3780)) == value) {
        return;
    }
    *reinterpret_cast<void**>(NFS_AT_INT(bss_009B3780)) = value;
    if (*reinterpret_cast<void**>(NFS_AT_INT(data_00903320)) == nullptr) return;
    if (*reinterpret_cast<void**>(NFS_AT_INT(data_008F2918)) == nullptr) return;
    void* head = *reinterpret_cast<void**>(NFS_AT_INT(activeWorldInstance));
    if (head == nullptr) return;
    // The walk below never reads a field to compare, so it never returns
    // early and always completes; nothing follows it.
}

}  // namespace nfs::sweep03

NFS_BIND_CODE(0x00744850, nfs::sweep03::RefreshGlobalListCache);
NFS_DIAGNOSTIC_CODE(0x00744850, nfs::sweep03::RefreshGlobalListCache);
