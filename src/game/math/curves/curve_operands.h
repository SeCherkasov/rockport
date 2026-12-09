#pragma once
#if !defined(__x86_64__)
#include "core/original.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/original_data/shared/angular_and_sample_constants.h"
#include "game/math/original_data/split_scalar_operands.h"
#endif
namespace nfs::math {
// Algorithm coefficients; i686 reads the original live scalar operands.
struct CurveOperands {
    static float Zero() {
#if defined(__x86_64__)
        return 0.0f;
#else
        return *reinterpret_cast<const float*>(NFS_AT(sharedFloatZero));
#endif
    }
    static float One() {
#if defined(__x86_64__)
        return 1.0f;
#else
        return *reinterpret_cast<const float*>(NFS_AT(sharedUnitAndBaseInterface));
#endif
    }
    static float Half() {
#if defined(__x86_64__)
        return 0.5f;
#else
        return *reinterpret_cast<const float*>(NFS_AT(sharedGeneralHalf));
#endif
    }
    static float EndpointTolerance() {
#if defined(__x86_64__)
        return 1e-7f;
#else
        return *reinterpret_cast<const float*>(NFS_AT(curveEndpointTolerance));
#endif
    }
    static float IndexBias() {
#if defined(__x86_64__)
        return 0.5f;
#else
        return *reinterpret_cast<const float*>(NFS_AT(cameraCurveHalfRecord));
#endif
    }
    static float NegativeOne() {
#if defined(__x86_64__)
        return -1.0f;
#else
        return *reinterpret_cast<const float*>(NFS_AT(earlySharedFloatNegativeOne));
#endif
    }
    static float Three() {
#if defined(__x86_64__)
        return 3.0f;
#else
        return *reinterpret_cast<const float*>(NFS_AT(sharedFloat3));
#endif
    }
    static float Five() {
#if defined(__x86_64__)
        return 5.0f;
#else
        return *reinterpret_cast<const float*>(NFS_AT(earlySharedFloatFive));
#endif
    }
    static float Two() {
#if defined(__x86_64__)
        return 2.0f;
#else
        return *reinterpret_cast<const float*>(NFS_AT(earlySharedFloatTwo));
#endif
    }
    static float Four() {
#if defined(__x86_64__)
        return 4.0f;
#else
        return *reinterpret_cast<const float*>(NFS_AT(earlySharedFloatFour));
#endif
    }
    static float GeometryEpsilon() {
#if defined(__x86_64__)
        return 0.0001f;
#else
        return *reinterpret_cast<const float*>(NFS_AT(sharedGeometryEpsilon));
#endif
    }
    static float NegativeGeometryEpsilon() {
#if defined(__x86_64__)
        return -0.0001f;
#else
        return *reinterpret_cast<const float*>(NFS_AT(geometryNegativeTolerance));
#endif
    }
    static float MillisecondsPerSecond() {
#if defined(__x86_64__)
        return 1000.0f;
#else
        return *reinterpret_cast<const float*>(NFS_AT(sharedMillisecondsPerSecond));
#endif
    }
};
} // namespace nfs::math
