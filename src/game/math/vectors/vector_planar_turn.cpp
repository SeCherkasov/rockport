#include "game/math/vectors/vector_planar_turn.h"
#include "game/math/calculation.h"
#include "game/math/native_transcendentals.h"
#if defined(__i386__)
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/objects.h"
#endif
namespace nfs::math {
namespace {
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
#if defined(__i386__)
float SquareRoot(float value) {
    float result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
#else
Calculation SquareRoot(float value) {
    // FSQRT's reply stays in the register until its consumer's F32 store.
    return WithPrecision([&]<class Real>() -> Calculation {
        return static_cast<Real>(nfs::SquareRoot(value));
    });
#endif
}
float One() {
#if defined(__i386__)
    return *reinterpret_cast<const float*>(NFS_AT_INT(sharedUnitAndBaseInterface));
#else
    return 1.0f;
#endif
}
float Half() {
#if defined(__i386__)
    return *reinterpret_cast<const float*>(NFS_AT_INT(sharedGeneralHalf));
#else
    return 0.5f;
#endif
}
float Zero() {
#if defined(__i386__)
    return *reinterpret_cast<const float*>(NFS_AT_INT(sharedFloatZero));
#else
    return 0.0f;
#endif
}
float NegativeOne() {
#if defined(__i386__)
    return *reinterpret_cast<const float*>(NFS_AT_INT(earlySharedFloatNegativeOne));
#else
    return -1.0f;
#endif
}
inline void PlanarTurn(const float* from, const float* to, float* result) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = float;
#endif
    const float dot = static_cast<Real>(from[1]) * to[1] + static_cast<Real>(from[0]) * to[0];
    const float reach = static_cast<Real>(SquareRoot(static_cast<Real>(from[0]) * from[0] + static_cast<Real>(from[1]) * from[1])) *
                        SquareRoot(static_cast<Real>(to[0]) * to[0] + static_cast<Real>(to[1]) * to[1]);

    At<unsigned>(result, 0x0) = 0;
    At<unsigned>(result, 0x8) = 0;

    const float halved =
        (static_cast<Real>(dot) / reach + One()) * Half();
#if defined(__i386__)
    const float sine = SquareRoot(One() - halved);
#else
    const Real sine = SquareRoot(One() - halved);
#endif
    result[1] = sine;
    result[3] = SquareRoot(halved);

    if (static_cast<Real>(from[0]) * to[1] - static_cast<Real>(from[1]) * to[0] > Zero()) {
        result[1] = sine * NegativeOne();
    }
#if defined(__x86_64__)
    });
#endif
}
}
void PublishPlanarTurn(const float* from, const float* to, float* result) {
    PlanarTurn(from, to, result);
}
void NFS_VECTOR_STDCALL PublishPlanarTurnOwned(const float* from, const float* to,
                                        float* result) {
    PlanarTurn(from, to, result);
}
} // namespace nfs::math
