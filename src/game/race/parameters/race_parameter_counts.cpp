#include "game/race/parameters/race_parameters.h"

#include "core/hook.h"
#include "game/attrib/collections/collection_handle.h"
#include "platform/runtime_cleanup.h"

namespace nfs::race {
namespace {
struct AttributeCount {
    attrib::EntryCursor cursor;
    const attrib::EntryCursor* found;
    unsigned count;
};

void CountFoundAttribute(void* payload) {
    auto& lookup = *static_cast<AttributeCount*>(payload);
    lookup.count = lookup.found->Count();
}

void ReleaseAttributeCursor(void* payload) {
    static_cast<AttributeCount*>(payload)->cursor.Release();
}

unsigned CountAttribute(attrib::CollectionHandle* attributes, unsigned key) {
    AttributeCount lookup;
    lookup.found = attrib::HandleFindCursor(attributes, &lookup.cursor, key);
    // 0x005D964A / 0x005D9A3A arm cleanup after FindCursor succeeds.
    // Count takes the returned pointer; release always uses the local cursor.
    platform::RunWithRuntimeCleanup(CountFoundAttribute, ReleaseAttributeCursor, &lookup);
    return lookup.count;
}
}  // namespace

// 0x005D9620 and the jump entry 0x005DCFD0 use the same attribute.
__attribute__((force_align_arg_pointer)) unsigned NFS_THISCALL
RaceParameters::CountBarrierAttributes(attrib::CollectionHandle* attributes) {
    return CountAttribute(attributes, 0xe244f26bu);
}

// 0x005D9A10 uses the route point attribute.
__attribute__((force_align_arg_pointer)) unsigned NFS_THISCALL
RaceParameters::CountRoutePointAttributes(attrib::CollectionHandle* attributes) {
    return CountAttribute(attributes, 0x34aae3fcu);
}

unsigned RaceParameters::BarrierCount() const {
    Refresh();
    return CountBarrierAttributes(attributes);
}

unsigned RaceParameters::RoutePointCount() const {
    Refresh();
    return CountRoutePointAttributes(attributes);
}
}  // namespace nfs::race

NFS_BIND_CODE(0x005d9620, nfs::race::RaceParameters::CountBarrierAttributes);
NFS_DIAGNOSTIC_CODE(0x005d9620, nfs::race::RaceParameters::CountBarrierAttributes);
NFS_BIND_CODE(0x005d9a10, nfs::race::RaceParameters::CountRoutePointAttributes);
NFS_DIAGNOSTIC_CODE(0x005d9a10, nfs::race::RaceParameters::CountRoutePointAttributes);
NFS_BIND_CODE(0x005dcfd0, nfs::race::RaceParameters::CountBarrierAttributes);
NFS_DIAGNOSTIC_CODE(0x005dcfd0, nfs::race::RaceParameters::CountBarrierAttributes);
