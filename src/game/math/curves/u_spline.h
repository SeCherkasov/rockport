#include "game/math/calculation.h"
#pragma once
#include "core/original.h"
#include <cstddef>

namespace nfs::math {

// Four raw control rows, two retained vector slots and the native node list.
// Embedded WRoadNav splines have a 0x70-byte stride.
struct USpline {
    unsigned controlRows[4][4];
    unsigned unk_40[4];
    unsigned unk_50[4];
    unsigned basisKind;
    struct NodeList {
        unsigned unk_00;
        void* sentinel;
        unsigned count;
    } nodes;

    USpline* Initialize();
    void* Destroy() { return DestroyEntry(this); }
    static void* NFS_THISCALL DestroyEntry(USpline* spline);
    void SetGeometry(const unsigned* first, const unsigned* second,
                     const unsigned* third, const unsigned* fourth);
    void Evaluate(unsigned parameterWord, float* result);
    void Derivative(unsigned parameterWord, float* result);
    void SecondDerivative(unsigned parameterWord, float* result);
    void Tangent(unsigned parameterWord, float* result);
    ::nfs::math::Calculation Curvature(unsigned parameterWord);
    ::nfs::math::Calculation CurvatureXZ(unsigned parameterWord);

private:
    void EvaluateBasis(unsigned parameterWord, float* result,
                       const void* firstBasis, const void* secondBasis);
};
#if !defined(__x86_64__)
static_assert(offsetof(USpline, controlRows) == 0);
static_assert(offsetof(USpline, unk_40) == 0x40);
static_assert(offsetof(USpline, unk_50) == 0x50);
static_assert(offsetof(USpline, basisKind) == 0x60);
static_assert(offsetof(USpline, nodes) == 0x64);
static_assert(offsetof(USpline, nodes.sentinel) == 0x68);
static_assert(offsetof(USpline, nodes.count) == 0x6c);
static_assert(sizeof(USpline) == 0x70);
#else
static_assert(sizeof(USpline) == 0x80);
static_assert(offsetof(USpline, nodes) == 0x68);
static_assert(offsetof(USpline, nodes.sentinel) == 0x70);
#endif
}  // namespace nfs::math
