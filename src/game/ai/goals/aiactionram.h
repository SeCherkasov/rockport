#pragma once
#include <cstddef>
namespace nfs::ai {
struct RamActionServices;
namespace ram { struct SeekFrame; struct SteeringFrame; struct UpdateFrame; }
struct __attribute__((may_alias)) AIActionRam {
#if defined(__x86_64__)
    const void* volatile table;
#else
    volatile unsigned table;
#endif
    unsigned char unknown04[4];
#if defined(__x86_64__)
    const void* volatile secondaryTable;
#else
    volatile unsigned secondaryTable;
#endif
    unsigned char unknown0c[0x24];
    void* volatile owner;
    unsigned char unknown34[0x14];
    void* volatile vehicle;
    void* volatile rigidBody;
    void* volatile speedController;
    void* volatile seekOffsets;
    void* volatile part;
    void* volatile controls;
    volatile unsigned char alternatingSide;
    unsigned char unknown61[3];
    volatile float limitedSpeed;
#if defined(__x86_64__)
    const RamActionServices* services;
#endif

    static AIActionRam* Construct(void*,void* const*,unsigned);
    static void* Create(const unsigned&);
    void BindOwner(void* const*,volatile int&);
    void AssignAlternatingSide();
    void* Destroy();
    void* Delete(const unsigned&);
    void RebindInterfaces(const unsigned*);
    void InitializeSpeedLimit();
    unsigned IsVehicleActive();
    unsigned IsTargetClearOrInactive();
    float* GetSeekPosition(float* const&,unsigned&);
    void SnapshotAnchorMotion(ram::SeekFrame&);
    void ChooseSeekDirection(ram::SeekFrame&);
    void NormalizeSeekBasis(ram::SeekFrame&);
    void BuildSeekGeometry(ram::SeekFrame&);
    bool ShouldDetour(ram::SeekFrame&,unsigned&);
    bool IntersectsDetourCircle(ram::SeekFrame&,unsigned&);
    void SelectDetour(ram::SeekFrame&,unsigned&);
    float* PublishSeek(ram::SeekFrame&,float* const&,bool);
    void SnapshotSteering(ram::SteeringFrame&);
    float* UpdateSeek(float* const&,const float*&,const unsigned&);
    void ReadPullWeight(ram::UpdateFrame&);
    void ReadSpeedTarget(ram::UpdateFrame&);
    void TuneSpeedLimit(ram::UpdateFrame&);
    unsigned BrakeAtTarget();
    unsigned DriveAtSeek(ram::UpdateFrame&);
    unsigned Update(const unsigned&);
};
#if !defined(__x86_64__)
static_assert(offsetof(AIActionRam,table)==0);
static_assert(offsetof(AIActionRam,secondaryTable)==8);
static_assert(offsetof(AIActionRam,owner)==0x30);
static_assert(offsetof(AIActionRam,vehicle)==0x48);
static_assert(offsetof(AIActionRam,rigidBody)==0x4c);
static_assert(offsetof(AIActionRam,speedController)==0x50);
static_assert(offsetof(AIActionRam,seekOffsets)==0x54);
static_assert(offsetof(AIActionRam,part)==0x58);
static_assert(offsetof(AIActionRam,controls)==0x5c);
static_assert(offsetof(AIActionRam,alternatingSide)==0x60);
static_assert(offsetof(AIActionRam,limitedSpeed)==0x64);
static_assert(sizeof(AIActionRam)==0x68);
#endif
}
