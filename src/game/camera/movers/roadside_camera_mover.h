#pragma once
#include <cstddef>
#include "core/original.h"
namespace nfs::camera {
// Descriptive name: kind6, ctor47AA20, table894D10, update47DE30.
struct __attribute__((may_alias)) RoadsideCameraMover {
    volatile unsigned table;
    unsigned char unk_04[0x0c];
    volatile unsigned recordIndex;
    unsigned char unk_14[8];
    void* volatile renderer;
    unsigned char unk_20[0x60];
    float eye[4];
    float aim[4];
    void* volatile target;
    volatile float angle, velocity, previousAngle, scaledAngle;
    volatile float unk_b4, unk_b8, unk_bc, unk_c0, unk_c4, blend;
    volatile unsigned short turnCount, placementCount;
    volatile unsigned char flags;
    unsigned char unk_d1[3];
    volatile unsigned profile;
    unsigned char unk_d8[8];

    RoadsideCameraMover* Construct(unsigned record,
        void* const volatile& actualTarget, const volatile unsigned char& actualFlags);
    void Destroy();
    static RoadsideCameraMover* DeleteArgument(RoadsideCameraMover*,
        const volatile unsigned& actualFlags);
    void* Target() const;
    void PlaceEye();
    void UpdateArgument(const volatile unsigned& actualStep);
private:
    struct Construction;
    struct Placement;
    struct FrameState;
    static void ConstructBody(void*);
    static void UnwindConstruction(void*);
    static void PlaceBody(void*);
    static void UnwindPlacement(void*);
    void SelectProfile();
    void PredictTarget(Placement&);
    void ScoreRoadCandidates(Placement&);
    void ScoreSideCandidates(Placement&);
    void ChooseEye(Placement&);
    void FinishSelection();
    void PublishPlacementRenderer();
    void BuildLensAndDirection(FrameState&);
    void BuildAimAndFrame(FrameState&);
    void SettleAndSubmit(FrameState&, const volatile unsigned& actualStep);
    void MarkVisibleTarget();
};
static_assert(sizeof(RoadsideCameraMover)==0xe0);
static_assert(offsetof(RoadsideCameraMover,recordIndex)==0x10);
static_assert(offsetof(RoadsideCameraMover,renderer)==0x1c);
static_assert(offsetof(RoadsideCameraMover,eye)==0x80);
static_assert(offsetof(RoadsideCameraMover,aim)==0x90);
static_assert(offsetof(RoadsideCameraMover,target)==0xa0);
static_assert(offsetof(RoadsideCameraMover,angle)==0xa4);
static_assert(offsetof(RoadsideCameraMover,scaledAngle)==0xb0);
static_assert(offsetof(RoadsideCameraMover,blend)==0xc8);
static_assert(offsetof(RoadsideCameraMover,turnCount)==0xcc);
static_assert(offsetof(RoadsideCameraMover,placementCount)==0xce);
static_assert(offsetof(RoadsideCameraMover,flags)==0xd0);
static_assert(offsetof(RoadsideCameraMover,profile)==0xd4);
void* __attribute__((noipa,optimize("no-optimize-sibling-calls"))) NFS_THISCALL
ConstructRoadsideCameraMover(void*,unsigned record,void* target,unsigned flags);
}
