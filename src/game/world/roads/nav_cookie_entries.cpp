#include "core/original.h"
#include "core/hook.h"
#include "game/world/roads/nav_cookie.h"
#include "game/world/roads/cookie_trail.h"
#include "game/world/roads/road_lane_profile.h"
#include "game/world/roads/road_nav_with_cookies.h"

namespace nfs::world {
void NFS_THISCALL SetSegmentParameter_764c20(void* self, float parameter) {
    using RawWord = unsigned __attribute__((may_alias));
    static_cast<NavCookie*>(self)->SetSegmentParameter(
        *reinterpret_cast<const volatile RawWord*>(&parameter));
}
int NFS_THISCALL NthSlotOfKindUp_76e8e0(const void* self, int which, unsigned char upward) {
    return static_cast<const RoadLaneProfile*>(self)->NthTrafficLane(which, upward);
}
int NFS_THISCALL NthSlot_773a80(void* self, int which, unsigned char first, unsigned char second) {
    return static_cast<const RoadLaneProfile*>(self)->NthTrafficLane(which, first, second);
}
void* NFS_THISCALL Construct_410700(void* self) {
    return static_cast<WRoadNavWithCookies*>(self)->Initialize();
}
}
namespace nfs::sweep04 {
void* NFS_THISCALL IndexIntoRing_7698a0(void* self, unsigned index) {
    return static_cast<::nfs::world::CookieTrail*>(self)->NthOldest(index);
}
}
namespace nfs::shape10 {
template<unsigned Shift, unsigned Words>
void NFS_THISCALL PushIntoRing(void* self, const void* source) {
    static_assert(Shift == 6 && Words == 16);
    static_cast<::nfs::world::CookieTrail*>(self)->Push(*static_cast<const ::nfs::world::NavCookie*>(source));
}
}
namespace nfs::ai {
void NFS_THISCALL Destroy_4047b0(void* self) {
    static_cast<::nfs::world::WRoadNavWithCookies*>(self)->Destroy();
}
}
NFS_BIND_CODE(0x00764c20, nfs::world::SetSegmentParameter_764c20);
NFS_DIAGNOSTIC_CODE(0x00764c20, nfs::world::SetSegmentParameter_764c20);
NFS_BIND_CODE(0x007698a0, nfs::sweep04::IndexIntoRing_7698a0);
NFS_DIAGNOSTIC_CODE(0x007698a0, nfs::sweep04::IndexIntoRing_7698a0);
NFS_BIND_CODE(0x00769900, nfs::shape10::PushIntoRing<0x6u, 0x10u>);
NFS_DIAGNOSTIC_CODE(0x00769900, nfs::shape10::PushIntoRing<0x6u, 0x10u>);
NFS_BIND_CODE(0x0076e8e0, nfs::world::NthSlotOfKindUp_76e8e0);
NFS_DIAGNOSTIC_CODE(0x0076e8e0, nfs::world::NthSlotOfKindUp_76e8e0);
NFS_BIND_CODE(0x00773a80, nfs::world::NthSlot_773a80);
NFS_DIAGNOSTIC_CODE(0x00773a80, nfs::world::NthSlot_773a80);
NFS_BIND_CODE(0x00410700, nfs::world::Construct_410700);
NFS_DIAGNOSTIC_CODE(0x00410700, nfs::world::Construct_410700);
NFS_BIND_CODE(0x004047b0, nfs::ai::Destroy_4047b0);
NFS_DIAGNOSTIC_CODE(0x004047b0, nfs::ai::Destroy_4047b0);
