#include "core/original.h"
#include "game/world/roads/wroadnav.h"

#include "core/hook.h"

NFS_BIND_CODE(0x007658a0, nfs::world::WRoadNav::SetPathPolicy);
NFS_DIAGNOSTIC_CODE(0x007658a0, nfs::world::WRoadNav::SetPathPolicy);

namespace {
using RawWord = unsigned __attribute__((may_alias));
unsigned ReadWord(const float& value) { return *reinterpret_cast<const volatile RawWord*>(&value); }
}

namespace nfs::world {
int NFS_THISCALL WRoadNav_SetRaceFilter(void* self, unsigned char asked) {
    return static_cast<WRoadNav*>(self)->SetRaceFilter(asked);
}

int NFS_THISCALL WRoadNav_IsOccluded(void* self) {
    return static_cast<WRoadNav*>(self)->IsOccluded();
}

bool NFS_THISCALL WRoadNav_IsWrongWay(const void* self) {
    return static_cast<const WRoadNav*>(self)->IsWrongWay();
}

bool NFS_THISCALL WRoadNav_IsSegmentInPath(const void* self, unsigned code) {
    return static_cast<const WRoadNav*>(self)->IsSegmentInPath(code);
}

unsigned NFS_THISCALL Finding_770090(void* self) {
    return static_cast<WRoadNav*>(self)->IsFinding();
}

void NFS_THISCALL ResetCookieTrail_774230(void* self) {
    static_cast<WRoadNav*>(self)->ResetCookieTrail();
}

long double NFS_THISCALL Snap_7749a0(void* self, unsigned bits) {
    return static_cast<WRoadNav*>(self)->Snap(bits);
}

void NFS_THISCALL InitFromOtherNav_777660(void* self, void* other,
                                          unsigned char reverse) {
    static_cast<WRoadNav*>(self)->InitializeFromOther(static_cast<WRoadNav*>(other), reverse);
}

void NFS_THISCALL ChangeLanes_778250(void* self, float offset, float time) {
    static_cast<WRoadNav*>(self)->ChangeLanes(ReadWord(offset), ReadWord(time));
}

unsigned char NFS_THISCALL CanTrafficSpawn_778820(void* self) {
    return static_cast<WRoadNav*>(self)->CanTrafficSpawn();
}

bool NFS_THISCALL IsPointInCookieTrail_778e50(void* self, const float* point,
                                              float margin) {
    return static_cast<WRoadNav*>(self)->IsPointInCookieTrail(point, margin);
}

void NFS_THISCALL SnapToSelectableLane_77ba80(void* self) {
    static_cast<WRoadNav*>(self)->SnapToSelectableLane();
}

void NFS_THISCALL Reverse_77bac0(void* self) {
    static_cast<WRoadNav*>(self)->Reverse();
}

bool NFS_THISCALL ChangeDragDecision_77bf60(void* self, int direction) {
    return static_cast<WRoadNav*>(self)->ChangeDragDecision(direction);
}

void NFS_THISCALL ChangeDragLanes_786330(void* self, int direction) {
    static_cast<WRoadNav*>(self)->ChangeDragLanes(direction);
}

long double NFS_THISCALL Snap_76e340(void* self, float offset, int segment,
                                     int end) {
    return static_cast<WRoadNav*>(self)->SnapForSegment(ReadWord(offset), segment, end);
}

int NFS_THISCALL ClosestCookie_775a00(void* self, unsigned first,
                                      unsigned last) {
    return static_cast<WRoadNav*>(self)->ClosestCookie(first, last);
}

void NFS_THISCALL ResetRaceObject_774260(void* self) {
    static_cast<WRoadNav*>(self)->Reset();
}

void NFS_THISCALL WRoadNav_PrivateIncNavPosition(void* self, float distance,
                                           const float* heading) {
    static_cast<WRoadNav*>(self)->AdvanceAlongLink(ReadWord(distance), heading);
}

void NFS_THISCALL WRoadNav_IncNavPosition(
    void* self, float distance, const float* heading, float speed) {
    static_cast<WRoadNav*>(self)->Advance(ReadWord(distance), heading, ReadWord(speed));
}

}  // namespace nfs::world

namespace nfs::sweep13 {
void* NFS_THISCALL Constructor_77b9e0(void* self) {
    return static_cast<world::WRoadNav*>(self)->Initialize();
}
void NFS_THISCALL Destructor_76e220(void* self) {
    static_cast<world::WRoadNav*>(self)->Destroy();
}
}

namespace nfs::math {
void NFS_THISCALL SeatOnLink_777d30(void* self, short index, float along,
                                 const float* point, const float* reference,
                                 unsigned char keepSeat) {
    static_cast<world::WRoadNav*>(self)->SeatOnLink(index, ReadWord(along), point, reference, keepSeat);
}
}

NFS_BIND_CODE(0x00404570, nfs::world::WRoadNav_SetRaceFilter);
NFS_DIAGNOSTIC_CODE(0x00404570, nfs::world::WRoadNav_SetRaceFilter);
NFS_BIND_CODE(0x004046b0, nfs::world::WRoadNav_IsOccluded);
NFS_DIAGNOSTIC_CODE(0x004046b0, nfs::world::WRoadNav_IsOccluded);
NFS_BIND_CODE(0x00765fd0, nfs::world::WRoadNav_IsWrongWay);
NFS_DIAGNOSTIC_CODE(0x00765fd0, nfs::world::WRoadNav_IsWrongWay);
NFS_BIND_CODE(0x00766640, nfs::world::WRoadNav_IsSegmentInPath);
NFS_DIAGNOSTIC_CODE(0x00766640, nfs::world::WRoadNav_IsSegmentInPath);
NFS_BIND_CODE(0x00770090, nfs::world::Finding_770090);
NFS_DIAGNOSTIC_CODE(0x00770090, nfs::world::Finding_770090);
NFS_BIND_CODE(0x00774230, nfs::world::ResetCookieTrail_774230);
NFS_DIAGNOSTIC_CODE(0x00774230, nfs::world::ResetCookieTrail_774230);
NFS_BIND_CODE(0x007749a0, nfs::world::Snap_7749a0);
NFS_DIAGNOSTIC_CODE(0x007749a0, nfs::world::Snap_7749a0);
NFS_BIND_CODE(0x00777660, nfs::world::InitFromOtherNav_777660);
NFS_DIAGNOSTIC_CODE(0x00777660, nfs::world::InitFromOtherNav_777660);
NFS_BIND_CODE(0x00778250, nfs::world::ChangeLanes_778250);
NFS_DIAGNOSTIC_CODE(0x00778250, nfs::world::ChangeLanes_778250);
NFS_BIND_CODE(0x00778820, nfs::world::CanTrafficSpawn_778820);
NFS_DIAGNOSTIC_CODE(0x00778820, nfs::world::CanTrafficSpawn_778820);
NFS_BIND_CODE(0x00778e50, nfs::world::IsPointInCookieTrail_778e50);
NFS_DIAGNOSTIC_CODE(0x00778e50, nfs::world::IsPointInCookieTrail_778e50);
NFS_BIND_CODE(0x0077ba80, nfs::world::SnapToSelectableLane_77ba80);
NFS_DIAGNOSTIC_CODE(0x0077ba80, nfs::world::SnapToSelectableLane_77ba80);
NFS_BIND_CODE(0x0077bac0, nfs::world::Reverse_77bac0);
NFS_DIAGNOSTIC_CODE(0x0077bac0, nfs::world::Reverse_77bac0);
NFS_BIND_CODE(0x0077bf60, nfs::world::ChangeDragDecision_77bf60);
NFS_DIAGNOSTIC_CODE(0x0077bf60, nfs::world::ChangeDragDecision_77bf60);
NFS_BIND_CODE(0x00786330, nfs::world::ChangeDragLanes_786330);
NFS_DIAGNOSTIC_CODE(0x00786330, nfs::world::ChangeDragLanes_786330);
NFS_BIND_CODE(0x0076e340, nfs::world::Snap_76e340);
NFS_DIAGNOSTIC_CODE(0x0076e340, nfs::world::Snap_76e340);
NFS_BIND_CODE(0x00775a00, nfs::world::ClosestCookie_775a00);
NFS_DIAGNOSTIC_CODE(0x00775a00, nfs::world::ClosestCookie_775a00);
NFS_BIND_CODE(0x00774260, nfs::world::ResetRaceObject_774260);
NFS_DIAGNOSTIC_CODE(0x00774260, nfs::world::ResetRaceObject_774260);
NFS_BIND_CODE(0x007755a0, nfs::world::WRoadNav_PrivateIncNavPosition);
NFS_DIAGNOSTIC_CODE(0x007755a0, nfs::world::WRoadNav_PrivateIncNavPosition);
NFS_BIND_CODE(0x0077bba0, nfs::world::WRoadNav_IncNavPosition);
NFS_DIAGNOSTIC_CODE(0x0077bba0, nfs::world::WRoadNav_IncNavPosition);
NFS_BIND_CODE(0x0077b9e0, nfs::sweep13::Constructor_77b9e0);
NFS_DIAGNOSTIC_CODE(0x0077b9e0, nfs::sweep13::Constructor_77b9e0);
NFS_BIND_CODE(0x0076e220, nfs::sweep13::Destructor_76e220);
NFS_DIAGNOSTIC_CODE(0x0076e220, nfs::sweep13::Destructor_76e220);
NFS_BIND_CODE(0x00777d30, nfs::math::SeatOnLink_777d30);
NFS_DIAGNOSTIC_CODE(0x00777d30, nfs::math::SeatOnLink_777d30);

namespace nfs::world {
void NFS_THISCALL SetBoundPos_76f4a0(void* self, void* segment, float offset,
                                     unsigned char end) {
    static_cast<::nfs::world::WRoadNav*>(self)->SetBoundPos(segment, ReadWord(offset), end);
}
}
NFS_BIND_CODE(0x0076f4a0, nfs::world::SetBoundPos_76f4a0);
NFS_DIAGNOSTIC_CODE(0x0076f4a0, nfs::world::SetBoundPos_76f4a0);

namespace nfs::math {
void NFS_THISCALL WRoadNav_SetControlPos(void* self, void* record,
                                            unsigned char side) {
    static_cast<::nfs::world::WRoadNav*>(self)->SetControlPos(record, side);
}
}
NFS_BIND_CODE(0x0076f140, nfs::math::WRoadNav_SetControlPos);
NFS_DIAGNOSTIC_CODE(0x0076f140, nfs::math::WRoadNav_SetControlPos);

namespace nfs::sweep04 {
void NFS_THISCALL WRoadNav_RebuildSplines(void* self, void* record) {
    static_cast<::nfs::world::WRoadNav*>(self)->RebuildSplines(record);
}
}
NFS_BIND_CODE(0x00765c30, nfs::sweep04::WRoadNav_RebuildSplines);
NFS_DIAGNOSTIC_CODE(0x00765c30, nfs::sweep04::WRoadNav_RebuildSplines);

namespace nfs::memory {
void NFS_THISCALL WRoadNav_EvaluateSplines(void* self, void* record) {
    static_cast<::nfs::world::WRoadNav*>(self)->EvaluateSplines(record);
}
}
NFS_BIND_CODE(0x007753e0, nfs::memory::WRoadNav_EvaluateSplines);
NFS_DIAGNOSTIC_CODE(0x007753e0, nfs::memory::WRoadNav_EvaluateSplines);

namespace nfs::math {
void NFS_THISCALL WRoadNav_InitLaneOffset(void* self, const float* point) {
    static_cast<::nfs::world::WRoadNav*>(self)->InitLaneOffset(point);
}
}
NFS_BIND_CODE(0x00777770, nfs::math::WRoadNav_InitLaneOffset);
NFS_DIAGNOSTIC_CODE(0x00777770, nfs::math::WRoadNav_InitLaneOffset);

namespace nfs::math {
void NFS_THISCALL WRoadNav_UpdateCookieTrail(void* self, float threshold) {
    static_cast<::nfs::world::WRoadNav*>(self)->UpdateCookieTrail(ReadWord(threshold));
}
}
NFS_BIND_CODE(0x0076ec70, nfs::math::WRoadNav_UpdateCookieTrail);
NFS_DIAGNOSTIC_CODE(0x0076ec70, nfs::math::WRoadNav_UpdateCookieTrail);

namespace nfs::sweep04 {
void NFS_THISCALL WRoadNav_SetCookieTrail(void* self, unsigned char flag) {
    static_cast<::nfs::world::WRoadNav*>(self)->SetCookieTrail(flag);
}
}
NFS_BIND_CODE(0x0076e2d0, nfs::sweep04::WRoadNav_SetCookieTrail);
NFS_DIAGNOSTIC_CODE(0x0076e2d0, nfs::sweep04::WRoadNav_SetCookieTrail);

namespace nfs::world {
int NFS_THISCALL WRoadNav_ClosestCookieAhead(void* self, const void* point,
                                        void* records, int count, unsigned unused) {
    return static_cast<::nfs::world::WRoadNav*>(self)->ClosestCookieAhead(point, records, count, unused);
}
}
NFS_BIND_CODE(0x0076eed0, nfs::world::WRoadNav_ClosestCookieAhead);
NFS_DIAGNOSTIC_CODE(0x0076eed0, nfs::world::WRoadNav_ClosestCookieAhead);

namespace nfs::world {
unsigned char NFS_THISCALL WRoadNav_CookieCutter(void* self, void* region,
                                                 const void* point, float span,
                                                 unsigned char pushFar,
                                                 unsigned mark) {
    return static_cast<::nfs::world::WRoadNav*>(self)->CookieCutter(region, point, ReadWord(span), pushFar, mark);
}
}
NFS_BIND_CODE(0x00765cc0, nfs::world::WRoadNav_CookieCutter);
NFS_DIAGNOSTIC_CODE(0x00765cc0, nfs::world::WRoadNav_CookieCutter);

namespace nfs::world {
long double NFS_THISCALL WRoadNav_GetPathDistanceRemaining(void* self) {
    return static_cast<::nfs::world::WRoadNav*>(self)->GetPathDistanceRemaining();
}
}
NFS_BIND_CODE(0x007661d0, nfs::world::WRoadNav_GetPathDistanceRemaining);
NFS_DIAGNOSTIC_CODE(0x007661d0, nfs::world::WRoadNav_GetPathDistanceRemaining);

namespace nfs::world {
unsigned char NFS_THISCALL WRoadNav_GetShortcutNumber(void* self) {
    return static_cast<::nfs::world::WRoadNav*>(self)->GetShortcutNumber();
}
}
NFS_BIND_CODE(0x0076fde0, nfs::world::WRoadNav_GetShortcutNumber);
NFS_DIAGNOSTIC_CODE(0x0076fde0, nfs::world::WRoadNav_GetShortcutNumber);

namespace nfs::sweep13 {
void NFS_THISCALL WRoadNav_CancelPathFinding(void* self) {
    static_cast<::nfs::world::WRoadNav*>(self)->CancelPathFinding();
}
}
NFS_BIND_CODE(0x00770060, nfs::sweep13::WRoadNav_CancelPathFinding);
NFS_DIAGNOSTIC_CODE(0x00770060, nfs::sweep13::WRoadNav_CancelPathFinding);

namespace nfs::world {
void* NFS_THISCALL WRoadNav_GetOccludedPosition(void* self) {
    return static_cast<::nfs::world::WRoadNav*>(self)->GetOccludedPosition();
}
}
NFS_BIND_CODE(0x004106d0, nfs::world::WRoadNav_GetOccludedPosition);
NFS_DIAGNOSTIC_CODE(0x004106d0, nfs::world::WRoadNav_GetOccludedPosition);

namespace nfs::world {
void NFS_THISCALL UpdateOccluded_776600(void* self, unsigned char avoidables) {
    static_cast<::nfs::world::WRoadNav*>(self)->UpdateOccluded(avoidables);
}
}
NFS_BIND_CODE(0x00776600, nfs::world::UpdateOccluded_776600);
NFS_DIAGNOSTIC_CODE(0x00776600, nfs::world::UpdateOccluded_776600);

namespace nfs::world {
void NFS_THISCALL
HolePunch_775be0(void* self, void* cookies, int count, float lead,
                 float scale) {
    static_cast<::nfs::world::WRoadNav*>(self)->HolePunch(cookies, count, ReadWord(lead), ReadWord(scale));
}
}
NFS_BIND_CODE(0x00775be0, nfs::world::HolePunch_775be0);
NFS_DIAGNOSTIC_CODE(0x00775be0, nfs::world::HolePunch_775be0);

namespace nfs::ai {
void NFS_THISCALL StoreAndFlag_765850(void* self, void* trail) {
    static_cast<::nfs::world::WRoadNav*>(self)->AttachCookieTrail(
        static_cast<::nfs::world::CookieTrail*>(trail));
}
}
namespace nfs::math {
void NFS_THISCALL ClearCookieTrail_76e320(void* self) {
    static_cast<::nfs::world::WRoadNav*>(self)->ClearCookieTrail();
}
}
namespace nfs::world {
bool NFS_THISCALL WRoadNav_FindClosestOnPath(void* self, const float* point,
    float* closest, float* tangent, unsigned short* segment, float* parameter) {
    return static_cast<WRoadNav*>(self)->FindClosestOnPath(point, closest, tangent, segment, parameter);
}
}
NFS_BIND_CODE(0x00765850, nfs::ai::StoreAndFlag_765850);
NFS_DIAGNOSTIC_CODE(0x00765850, nfs::ai::StoreAndFlag_765850);
NFS_BIND_CODE(0x0076e320, nfs::math::ClearCookieTrail_76e320);
NFS_DIAGNOSTIC_CODE(0x0076e320, nfs::math::ClearCookieTrail_76e320);
NFS_BIND_CODE(0x00777f50, nfs::world::WRoadNav_FindClosestOnPath);
NFS_DIAGNOSTIC_CODE(0x00777f50, nfs::world::WRoadNav_FindClosestOnPath);
