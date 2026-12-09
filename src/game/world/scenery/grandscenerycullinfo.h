#pragma once

#include <cstddef>
#include "game/world/scenery/scenery_view_record.h"

namespace nfs::world {

// GrandSceneryCullInfo, as its methods read it, from the object base.
// Every offset is proven by a body that reads or writes it; a word read
// under two types stays At<> in the bodies and is not a field here.
// The size is not known here.
struct __attribute__((may_alias)) GrandSceneryCullInfo {
    SceneryViewRecord views[12];
    int viewCount;
    void* field_9c4;
    void* field_9c8;
    void* field_9cc;

    void RebuildFromViews();
    void PrepareBuckets();
};
static_assert(offsetof(GrandSceneryCullInfo, viewCount) == 0x9c0);
static_assert(offsetof(GrandSceneryCullInfo, field_9c4) == 0x9c4);
static_assert(offsetof(GrandSceneryCullInfo, field_9c8) == 0x9c8);
static_assert(offsetof(GrandSceneryCullInfo, field_9cc) == 0x9cc);

}  // namespace nfs::world
