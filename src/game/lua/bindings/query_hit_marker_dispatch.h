#pragma once

#include "game/lua/bindings/query_hit_marker.h"
#include "game/message/names/event_names.h"

namespace nfs::lua {

struct QueryHitMarkerDispatch {
    decltype(&QueryHitMarker::ReleaseStorage) releaseStorage;
    decltype(&message::event_names::EDynamicRegion) eventName;
};
static_assert(sizeof(QueryHitMarkerDispatch) == 8);
static_assert(offsetof(QueryHitMarkerDispatch, eventName) == 4);
extern const QueryHitMarkerDispatch queryHitMarkerDispatch
    __asm__("queryHitMarkerDispatch");

}  // namespace nfs::lua
