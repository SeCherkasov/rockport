#include "game/lua/bindings/query_hit_marker.h"
#include "game/world/roads/trackpathmanager.h"
#include "game/message/events/arena.h"
#include "game/lua/bindings/query_hit_marker_dispatch.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/lua/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::world {
void* NFS_THISCALL TrackPathManager_FindZone(void*, const float*, int, void*);
}

namespace nfs::lua {
unsigned QueryHitMarker::DispatchAddress() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return 0x008A6A8Cu;
#else
    return reinterpret_cast<unsigned>(&queryHitMarkerDispatch);
#endif
}

struct QueryHitMarker::Operation {
    QueryHitMarker* marker;
    alignas(16) float point[4];
};
struct __attribute__((may_alias)) QueryHitMarker::Hit {
    unsigned char unk_00[0x1a];
    volatile unsigned short marked;
};

void QueryHitMarker::PreparePoint(Operation& operation) {
    // Preserve both native F32 stores, including x87 NaN/sign behavior. Only
    // the first two words of the aligned query point belong to this operation.
    asm volatile("flds %[first]\n\tflds %[second]\n\tfchs\n\tfxch\n\t"
        "fstps %[x]\n\tfstps %[y]"
        : [x] "=m"(operation.point[0]), [y] "=m"(operation.point[1])
        : [first] "m"(operation.marker->unk_14),
          [second] "m"(operation.marker->unk_0c)
        : "memory", "st", "st(1)");
}
QueryHitMarker::Hit* QueryHitMarker::NextHit(Operation& operation, Hit* previous) {
    return static_cast<Hit*>(world::TrackPathManager_FindZone(
        &::nfs::world::TrackPathManager::Get(), operation.point, 10, previous));
}
void QueryHitMarker::MarkHits(void* payload) {
    auto& operation = *static_cast<Operation*>(payload);
    static_assert(offsetof(Hit, marked) == 0x1a);
    Hit* hit = NextHit(operation, nullptr);
    while (hit != nullptr) {
        const unsigned short marked = operation.marker->unk_08 != nullptr ? 1u : 0u;
        hit->marked = marked;
        hit = NextHit(operation, hit);
    }
}
void QueryHitMarker::RestoreBase(void* payload) {
    auto& operation = *static_cast<Operation*>(payload);
    // Own unwind map state0 invokes this same base destructor; the accepted
    // body only restores the base table and releases no borrowed query hits.
    message::QueuedEvent::ResetBaseStorage(operation.marker);
}
void* NFS_THISCALL QueryHitMarker::MarkAndRestore(QueryHitMarker* self) {
    self->table = DispatchAddress();
    Operation operation;
    operation.marker = self;
    PreparePoint(operation);
    // Native state0 becomes armed after both point stores. Cleanup runs on
    // normal completion and native unwind; the final query reply is null.
    platform::RunWithRuntimeCleanup(&MarkHits, &RestoreBase, &operation);
    return nullptr;
}
// 62BD70: marking completes before the incoming flag byte or size is read.
QueryHitMarker* QueryHitMarker::Release(const volatile unsigned char& flags) {
    MarkAndRestore(this);
    if ((flags & 1u) != 0) {
        message::EventArena::Account(this);
    }
    return this;
}

QueryHitMarker* NFS_THISCALL QueryHitMarker::ReleaseStorage(
    QueryHitMarker* self, unsigned flags) {
    return self->Release(*reinterpret_cast<const volatile unsigned char*>(&flags));
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x00621720, nfs::lua::QueryHitMarker::MarkAndRestore);
NFS_DIAGNOSTIC_CODE(0x00621720, nfs::lua::QueryHitMarker::MarkAndRestore);

NFS_BIND_CODE(0x0062bd70, nfs::lua::QueryHitMarker::ReleaseStorage);
NFS_DIAGNOSTIC_CODE(0x0062bd70, nfs::lua::QueryHitMarker::ReleaseStorage);
