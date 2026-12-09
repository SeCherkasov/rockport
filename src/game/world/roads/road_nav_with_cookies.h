#pragma once

#include "core/original.h"

#include "game/world/roads/wroadnav.h"

namespace nfs::world {

struct WRoadNavWithCookies {
    static WRoadNavWithCookies* NFS_THISCALL Delete(WRoadNavWithCookies* self, unsigned flags);
    WRoadNav nav;
    InlineCookieTrail trail;

    WRoadNavWithCookies* Initialize();
    void Destroy();
};
static_assert(offsetof(WRoadNavWithCookies, nav) == 0);
static_assert(offsetof(WRoadNavWithCookies, trail) == 0x2e8);
static_assert(sizeof(WRoadNavWithCookies) == 0xaf8);

}  // namespace nfs::world
