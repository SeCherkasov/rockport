#pragma once
#include <cstddef>
#include "core/original.h"
#include "game/math/calculation.h"

namespace nfs::ai {
namespace headram { struct SeekFrame; struct ClosingFrame; struct RamFrame; }
struct __attribute__((may_alias)) AIActionHeadOnRam {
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
    unsigned char unknown0c[0x3c];
    void* volatile vehicle;
    void* volatile rigidBody;
    void* volatile speedController;
    void* volatile seekOffsets;
    void* volatile part;
    volatile unsigned char alternatingSide;
    unsigned char unknown5d[3];

    static AIActionHeadOnRam* Construct(void*, void* const*, unsigned);
    static void* Create(const unsigned&);
    void BindOwner(void* const*, volatile int&);
    static void NFS_THISCALL BehaviorChangedEntry(AIActionHeadOnRam*, const void* message)
        __attribute__((force_align_arg_pointer, noipa));
    void AssignAlternatingSide();
    void* Destroy();
    void* Delete(const unsigned&);
    unsigned IsReady();
    unsigned IsClear();
    float* GetSeekPosition(float* const&);
    void SnapshotTargetMotion(headram::SeekFrame&);
    void ChooseDirection(headram::SeekFrame&);
    void NormalizeBasis(headram::SeekFrame&);
    float* ProjectSeek(headram::SeekFrame&, float* const&);
    math::Calculation MeasureClosingSpeed(const float* const&);
    void SnapshotRelativeState(headram::ClosingFrame&);
    math::Calculation ProjectClosingSpeed(headram::ClosingFrame&, const float* const&);
    void UpdateClosingSpeed();
    unsigned UpdateRam();
    void InitializeRamScratch(headram::RamFrame&);
    void ReadRamTarget(headram::RamFrame&);
    void RunRamAndPublishSteer(headram::RamFrame&);
    unsigned Drive();
};
#if !defined(__x86_64__)
static_assert(offsetof(AIActionHeadOnRam, table)==0);
static_assert(offsetof(AIActionHeadOnRam, secondaryTable)==8);
static_assert(offsetof(AIActionHeadOnRam, vehicle)==0x48);
static_assert(offsetof(AIActionHeadOnRam, rigidBody)==0x4c);
static_assert(offsetof(AIActionHeadOnRam, speedController)==0x50);
static_assert(offsetof(AIActionHeadOnRam, seekOffsets)==0x54);
static_assert(offsetof(AIActionHeadOnRam, part)==0x58);
static_assert(offsetof(AIActionHeadOnRam, alternatingSide)==0x5c);
static_assert(sizeof(AIActionHeadOnRam)==0x60);
#endif
}
