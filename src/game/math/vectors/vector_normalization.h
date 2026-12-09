#pragma once

#if defined(__i386__)
#include "core/original.h"
#endif

#include "game/math/calculation.h"

namespace nfs::math { using VectorScalar = Calculation; }

namespace nfs::sweep21 {
math::VectorScalar NormaliseFourInPlace(float* vector);
#if defined(__i386__)
math::VectorScalar NFS_THISCALL NormaliseThreeInPlace(float* vector);
#else
math::VectorScalar NormaliseThreeInPlace(float* vector);
#endif
}

namespace nfs::math {
float* NormaliseIntoGated(const float* source, float* destination);
void PublishUnitVector_40feb0(const float* source, float* destination);
float* NormaliseInPlace_410200(float* vector);

// Borrowed float triples/quads; no storage or layout changes are imposed.
class VectorNormalization {
public:
    static float* IntoGated(const float* source, float* destination);
    static void IntoOrZero(const float* source, float* destination);
    static float* GatedInPlace(float* vector);
    static VectorScalar ThreeInPlace(float* vector);
    static VectorScalar FourInPlace(float* vector);

private:
    friend float* NormaliseIntoGated(const float*, float*);
    friend void PublishUnitVector_40feb0(const float*, float*);
    friend VectorScalar ::nfs::sweep21::NormaliseFourInPlace(float*);
    static float* IntoGatedArguments(const float*& source, float* const& destination);
    static void IntoOrZeroArguments(const float*& source, float* const& destination);
    static VectorScalar FourInPlaceArgument(float*& vector);
};
}  // namespace nfs::math

namespace nfs::attrib {
// 0x004884A0: binary32 sum before the root, ordered aliasing writes.
void Normalise4_4884a0(const float* source, float* destination);
}
