#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::ai {

struct __attribute__((may_alias)) BoxFormationPoint {
    volatile float offset[3];
    volatile float reach[3];
    unsigned mode;
    unsigned goal;
};

// The allocator word is not initialized by the native base constructor.
struct BoxFormationPoints {
    unsigned unk_allocator;
    BoxFormationPoint* volatile first;
    BoxFormationPoint* volatile last;
    BoxFormationPoint* volatile capacity;
    void Append(const BoxFormationPoint& point);
};

struct __attribute__((may_alias)) BoxInFormation {
    const void* volatile table;
    unsigned volatile selectionLimit;
    unsigned volatile count;
    unsigned char volatile tighteningEnabled;
    unsigned char unk_0d[3];
    BoxFormationPoints points;
    float volatile shapeBlend;
    float volatile finisherTime;

    static BoxInFormation* NFS_THISCALL Construct(BoxInFormation*, void*, void*)
        __attribute__((naked, noipa));
    static void NFS_THISCALL Step(BoxInFormation*, unsigned, void*)
        __attribute__((naked, noipa));
    float FinisherTime() const;

private:
    struct Construction;
    static BoxInFormation* ExecuteConstruction(BoxInFormation*, volatile unsigned*)
        __attribute__((noipa));
    static void ExecuteStep(BoxInFormation*, volatile unsigned*) __attribute__((noipa));
    static void RunConstruction(void*);
    static void ReleaseConstruction(void*);
    void ReadTuning(void* provider);
    void BuildPoints(volatile unsigned& providerOrZero);
    void UpdateWeights(volatile unsigned* arguments);
    void PublishWeights(long double speedRatio);
};

static_assert(sizeof(BoxFormationPoint) == 0x20);
static_assert(offsetof(BoxFormationPoint, reach) == 0x0c);
static_assert(sizeof(BoxFormationPoints) == 0x10);
static_assert(offsetof(BoxFormationPoints, first) == 4);
static_assert(sizeof(BoxInFormation) == 0x28);
static_assert(offsetof(BoxInFormation, points) == 0x10);
static_assert(offsetof(BoxInFormation, shapeBlend) == 0x20);
static_assert(offsetof(BoxInFormation, finisherTime) == 0x24);

}  // namespace nfs::ai
