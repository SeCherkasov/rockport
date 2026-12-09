#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/world/roads/cookie_trail.h"
#include "game/math/curves/u_spline.h"
#if defined(__x86_64__)
#include "game/world/roads/road_path_search.h"
#include "game/world/roads/road_navigation_bindings.h"
#endif

namespace nfs::ai { struct path_spot; }

namespace nfs::world {
struct RoadSegmentConnection;
struct PathFinder;

// Road navigator storage is 0x2e8 bytes (0x0077B9E0/0x0076E220).
// Unnamed fields and padding remain observable by the remaining road providers.
struct WRoadNav {
    // 7658A0: ECX=self, raw policy word at S4; full EAX=policy, RET4.
    static unsigned NFS_THISCALL SetPathPolicy(WRoadNav* self, unsigned policy);
    WRoadNav* Initialize();
    #if defined(__x86_64__)
    static void InitializeAtSegment(WRoadNav*, unsigned segment, unsigned lane, unsigned offsetWord);
    static int InitializeAtPoint(WRoadNav*, const float* point, const float* heading, unsigned keepSeat, float scale);
    void PlaceOnSegment(short index, const float* point, const float* heading, unsigned char keepSeat);
    #else
    static void NFS_THISCALL InitializeAtSegment(WRoadNav*, unsigned segment,
        unsigned lane, unsigned offsetWord) __attribute__((naked, noipa));
    // Point/heading are pointer words; scale remains its original binary32 word.
    static int NFS_THISCALL InitializeAtPoint(WRoadNav*, unsigned point,
        unsigned heading, unsigned keepSeat, unsigned scaleWord)
        __attribute__((naked, noipa));
    #endif
    void Destroy();
    static void* NFS_THISCALL Delete(void* storage, unsigned flags);
    void Reset();
    void InitializeFromSpot(const ai::path_spot* spot);
    void SeatOnLink(short index, unsigned alongWord, const float* point,
                    const float* reference, unsigned char keepSeat);
    void InitializeFromOther(WRoadNav* other, unsigned char reverse);
    void Advance(unsigned distanceWord, const float* heading, unsigned speedWord);
    void AdvanceAlongLink(unsigned distanceWord, const float* heading);
    // 774430: actual four-word packet; mixed full EAX, RET16.
    static unsigned NFS_THISCALL ChooseNextSegment(WRoadNav*, const float*,
        float*, signed char*, signed char*)
#if defined(__i386__)
        __attribute__((naked, noipa))
#endif
        ;
    // 774C50: traffic continuation, actual four words, mixed full EAX/RET16.
    static unsigned NFS_THISCALL ChooseTrafficSegment(WRoadNav*, const float*,
        float*, signed char*, signed char*)
#if defined(__i386__)
        __attribute__((naked, noipa))
#endif
        ;
    int SetRaceFilter(unsigned char asked);
    int IsOccluded();
    bool IsWrongWay() const;
    bool IsSegmentInPath(unsigned code) const;
    bool IsOnLegalRoad();
    bool IsOnFlaggedRoad();
    unsigned IsFinding();
    bool FindPath(const void* target, const float* heading,
                  const unsigned char* allowed);
    static bool NFS_THISCALL FindPathEntry(WRoadNav*, const void*,
        const float*, const unsigned char*) __attribute__((naked, noipa));
    static int NFS_THISCALL FindPathNow(WRoadNav*, const void*,
        const float*, const unsigned char*);
    void ClearCookieTrail();
    void AttachCookieTrail(CookieTrail* trail);
    bool FindClosestOnPath(const float* point, float* closest, float* tangent,
                           unsigned short* segment, float* parameter);
    static float NFS_STDCALL FindClosestOnSpline(const float* reference,
        float* moving, float* progress, float span, unsigned segment)
        __attribute__((naked, noipa));
    void ResetCookieTrail();
    int ClosestCookie(unsigned first, unsigned last);
    math::Calculation Snap(unsigned offsetWord);
    math::Calculation SnapForSegment(unsigned offsetWord, int segment, int end);
    void ChangeLanes(unsigned offsetWord, unsigned timeWord);
    static bool NFS_THISCALL StepLane(WRoadNav* self, int direction);
    unsigned char CanTrafficSpawn();
    bool IsPointInCookieTrail(const float* point, float margin);
    // Native 0x7700B0: whole navigator ECX, signed segment + start flag, AL/RET8.
    static bool NFS_THISCALL IsSegmentInCookieTrail(
        const WRoadNav* self, int wanted, unsigned char flag);
    // Native 0x778910: full navigator ECX + borrowed point/heading, F32 ST0/RET8.
    static float NFS_THISCALL __attribute__((force_align_arg_pointer)) CookieTrailCurvature(
        WRoadNav* self, const float* point, const float* heading);
    void SnapToSelectableLane();
    void Reverse();
    bool ChangeDragDecision(int direction);
    void ChangeDragLanes(int direction);
    void SetBoundPos(void* segment, unsigned offsetWord, unsigned char end);
    void SetControlPos(void* record, unsigned char side);
    void RebuildSplines(void* record);
    void EvaluateSplines(void* record);
    void InitLaneOffset(const float* point);
    void UpdateCookieTrail(unsigned thresholdWord);
    void SetCookieTrail(unsigned char flag);
    int ClosestCookieAhead(const void* point, void* records, int count, unsigned unused);
    unsigned char CookieCutter(void* region, const void* point, unsigned spanWord, unsigned char pushFar, unsigned mark);
    math::Calculation GetPathDistanceRemaining();
    unsigned char GetShortcutNumber();
    void CancelPathFinding();
    void* GetOccludedPosition();
    void UpdateOccluded(unsigned char avoidables);
    void HolePunch(void* cookies, int count, unsigned leadWord, unsigned scaleWord);

    void* field_0;
    int field_4;
    CookieTrail* cookieTrail;
    using CookieStorage = NavCookie;
    union {
        CookieStorage currentCookie;
        struct {
        float field_c;
        float field_10;
        float field_14;
        float field_18;
        unsigned char pad_1c[0x10];
        float field_2c;
        float field_30;
        unsigned char pad_34[0x8];
        float field_3c;
        unsigned char pad_40[0x4];
        float field_44;
        unsigned char pad_48[0x4];
        };
    };
    float field_4c;
    unsigned char field_50;
    unsigned char field_51;
    unsigned char field_52;
    unsigned char field_53;
    unsigned char field_54;
    unsigned char trailEnabled;
    unsigned char unk_56[2];
    union {
        void* occlusion[2];
        int occlusionSide[2];
    };
    unsigned char field_60;
    unsigned char unk_61[3];
    unsigned unk_64;
    float trailMinimum[2];
    float trailMaximum[2];
    int navigationMode;
    int field_7c;
    unsigned laneType;
    void* vehicle;
    float field_88;
    unsigned char segmentEnd;
    unsigned char unk_8d;
    short segmentIndex;
    float segmentProgress;
    unsigned field_94;
    float position[3];
    float firstLaneEdge[3];
    float secondLaneEdge[3];
    union {
        struct { float field_bc, field_c0, field_c4; };
        float segmentDirection[3];
    };
    union {
        struct { float field_c8, field_cc, field_d0; };
        float segmentNearEnd[3];
    };
    union {
        struct { float field_d4, field_d8, field_dc; };
        float segmentFarEnd[3];
    };
    float unk_e0[3];
    float unk_ec[3];
    float unk_f8[3];
    float unk_104[3];
    float unk_110[3];
    float unk_11c[3];
    float unk_128[3];
    float unk_134[3];
    float unk_140[3];
    float unk_14c[3];
    float occlusionApex[3];
    float occludedPosition[3];
    using SplineStorage = math::USpline;
    SplineStorage splines[3];
    unsigned char field_2c0;
    signed char field_2c1;
    unsigned char pad_2c2[0x1];
    signed char field_2c3;
    float laneOffset;
    float laneStart;
    float laneTarget;
    float laneChangeDuration;
    float laneChangeElapsed;
    unsigned char unk_2d8;
    unsigned char unk_2d9;
    unsigned short field_2da;
    float field_2dc;
    int field_2e0;
    const unsigned short* pathSegments;
#if defined(__x86_64__)
    const RoadNavigationBindings* movementBindings;
    const RoadSearchBindings* searchBindings;
    RoadSearchResult searchResult;
#endif

private:
    struct TrafficChoice;
    static unsigned ChooseTraffic(WRoadNav*, volatile unsigned*, TrafficChoice*)
        __attribute__((noipa, force_align_arg_pointer));
    struct NeighbourChoice;
    static unsigned ChooseNeighbour(WRoadNav*, volatile unsigned*, NeighbourChoice*)
        __attribute__((noipa, force_align_arg_pointer));
    struct SplineWalk;
    static float WalkSpline(volatile unsigned* arguments, SplineWalk*)
        __attribute__((noipa, force_align_arg_pointer));
    static void* FindPathArguments(WRoadNav*, PathFinder*,
        const volatile unsigned*) __attribute__((noipa, force_align_arg_pointer));
    struct TrailCurvature;
    static void EstimateOcclusionBend(TrailCurvature&, const float*, const float*);
    static void MeasureTrailBend(TrailCurvature&);
    static int InitializePointArguments(WRoadNav*, volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    struct SegmentPlacement;
    static void InitializeSegmentArguments(WRoadNav*, volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    void OrientOnSegment(SegmentPlacement&, volatile unsigned*);
    void CopySegmentEndpoints(SegmentPlacement&, volatile unsigned*);
    void InitializeSegmentLane(SegmentPlacement&, volatile unsigned*);
    void RebuildSegmentPlacement(SegmentPlacement&, volatile unsigned*);
    RoadSegmentConnection* ResolveCurrentRoad();
    struct Lifetime;
    static void ConstructMembers(void* payload);
    static void DestroyMembers(void* payload);
    static void ReleaseSpline(void* payload);
    static void UnwindSplines(void* payload);
    void RefreshBothEnds(void* link);
};

#if !defined(__x86_64__)
static_assert(offsetof(WRoadNav, field_0) == 0x0);
static_assert(offsetof(WRoadNav, field_4) == 0x4);
static_assert(offsetof(WRoadNav, field_c) == 0xc);
static_assert(offsetof(WRoadNav, field_10) == 0x10);
static_assert(offsetof(WRoadNav, field_14) == 0x14);
static_assert(offsetof(WRoadNav, field_18) == 0x18);
static_assert(offsetof(WRoadNav, field_2c) == 0x2c);
static_assert(offsetof(WRoadNav, field_30) == 0x30);
static_assert(offsetof(WRoadNav, field_3c) == 0x3c);
static_assert(offsetof(WRoadNav, field_44) == 0x44);
static_assert(offsetof(WRoadNav, field_4c) == 0x4c);
static_assert(offsetof(WRoadNav, field_50) == 0x50);
static_assert(offsetof(WRoadNav, field_51) == 0x51);
static_assert(offsetof(WRoadNav, field_52) == 0x52);
static_assert(offsetof(WRoadNav, field_53) == 0x53);
static_assert(offsetof(WRoadNav, field_54) == 0x54);
static_assert(offsetof(WRoadNav, field_60) == 0x60);
static_assert(offsetof(WRoadNav, field_7c) == 0x7c);
static_assert(offsetof(WRoadNav, field_88) == 0x88);
static_assert(offsetof(WRoadNav, field_94) == 0x94);
static_assert(offsetof(WRoadNav, firstLaneEdge) == 0xa4);
static_assert(offsetof(WRoadNav, secondLaneEdge) == 0xb0);
static_assert(offsetof(WRoadNav, field_bc) == 0xbc);
static_assert(offsetof(WRoadNav, field_c0) == 0xc0);
static_assert(offsetof(WRoadNav, field_c4) == 0xc4);
static_assert(offsetof(WRoadNav, field_c8) == 0xc8);
static_assert(offsetof(WRoadNav, field_cc) == 0xcc);
static_assert(offsetof(WRoadNav, field_d0) == 0xd0);
static_assert(offsetof(WRoadNav, field_d4) == 0xd4);
static_assert(offsetof(WRoadNav, field_d8) == 0xd8);
static_assert(offsetof(WRoadNav, field_dc) == 0xdc);
static_assert(offsetof(WRoadNav, field_2c0) == 0x2c0);
static_assert(offsetof(WRoadNav, field_2c1) == 0x2c1);
static_assert(offsetof(WRoadNav, field_2c3) == 0x2c3);
static_assert(offsetof(WRoadNav, field_2da) == 0x2da);
static_assert(offsetof(WRoadNav, field_2dc) == 0x2dc);
static_assert(offsetof(WRoadNav, field_2e0) == 0x2e0);
static_assert(offsetof(WRoadNav, cookieTrail) == 0x8);
static_assert(offsetof(WRoadNav, trailEnabled) == 0x55);
static_assert(offsetof(WRoadNav, navigationMode) == 0x78);
static_assert(offsetof(WRoadNav, laneType) == 0x80);
static_assert(offsetof(WRoadNav, vehicle) == 0x84);
static_assert(offsetof(WRoadNav, segmentEnd) == 0x8c);
static_assert(offsetof(WRoadNav, segmentIndex) == 0x8e);
static_assert(offsetof(WRoadNav, segmentProgress) == 0x90);
static_assert(offsetof(WRoadNav, laneOffset) == 0x2c4);
static_assert(offsetof(WRoadNav, laneStart) == 0x2c8);
static_assert(offsetof(WRoadNav, laneTarget) == 0x2cc);
static_assert(offsetof(WRoadNav, laneChangeDuration) == 0x2d0);
static_assert(offsetof(WRoadNav, laneChangeElapsed) == 0x2d4);
static_assert(offsetof(WRoadNav, pathSegments) == 0x2e4);
static_assert(sizeof(WRoadNav::CookieStorage) == 0x40);
static_assert(offsetof(WRoadNav, occlusionSide) == 0x58);
static_assert(offsetof(WRoadNav, currentCookie) == 0xc);
static_assert(offsetof(WRoadNav, occlusionApex) == 0x158);
static_assert(offsetof(WRoadNav, occludedPosition) == 0x164);
static_assert(offsetof(WRoadNav, splines) == 0x170);
#endif

}  // namespace nfs::world

#if !defined(__x86_64__)
static_assert(sizeof(nfs::world::WRoadNav) == 0x2e8);

static_assert(offsetof(nfs::world::WRoadNav, segmentDirection) == 0xbc);
static_assert(offsetof(nfs::world::WRoadNav, segmentNearEnd) == 0xc8);
static_assert(offsetof(nfs::world::WRoadNav, segmentFarEnd) == 0xd4);
#endif
