#include "game/math/vectors/vector_arithmetic.h"
#include "game/math/calculation.h"
#include "game/math/native_transcendentals.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// EulerToQuaternion, zSim.obj.

namespace nfs::math {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(self) + offset);
}


// Evaluation width follows the target; output fields retain binary32 stores.
template<class Real> Real Wide(float value) { return value; }

}  // namespace

// 0x006E91C0. Three angles into a quaternion. The angles arrive as fractions
// of a turn, halved here because the quaternion wants half angles and handed
// one at a time to the game's own sine-cosine pair.
//
// Six of the products are computed once and used twice, and the original keeps
// all six in x87 registers between the two uses. Native x64 uses binary64
// intermediates and preserves the four binary32 stores.
void EulerToQuaternion_6e91c0(const void* angles, void* result) {
    return ::nfs::math::WithPrecision([&]<class Real>() {
        float half[3];
        half[0] = Wide<Real>(At<float>(angles, 0x00)) * 0.5f;
        half[1] = Wide<Real>(At<float>(angles, 0x04)) * 0.5f;
        half[2] = Wide<Real>(At<float>(angles, 0x08)) * 0.5f;

        float sine[3];
        float cosine[3];
        ::nfs::math::SineCosineOfTurns(&half[0], &sine[0], &cosine[0]);
        ::nfs::math::SineCosineOfTurns(&half[1], &sine[1], &cosine[1]);
        ::nfs::math::SineCosineOfTurns(&half[2], &sine[2], &cosine[2]);

        const Real bothCosine = Wide<Real>(cosine[2]) * cosine[1];
        const Real bothSine = Wide<Real>(sine[2]) * sine[1];
        At<float>(result, 0x00) =
            bothCosine * sine[0] - bothSine * cosine[0];

        const Real sineThenCosine = Wide<Real>(sine[2]) * cosine[1];
        const Real cosineThenSine = Wide<Real>(cosine[2]) * sine[1];
        At<float>(result, 0x04) =
            cosineThenSine * cosine[0] + sineThenCosine * sine[0];
        At<float>(result, 0x08) =
            sineThenCosine * cosine[0] - cosineThenSine * sine[0];
        At<float>(result, 0x0c) =
            bothSine * sine[0] + bothCosine * cosine[0];
        });
}

}  // namespace nfs::math

#if defined(__i386__)
NFS_BIND_CODE(0x006e91c0, nfs::math::EulerToQuaternion_6e91c0);
NFS_DIAGNOSTIC_CODE(0x006e91c0, nfs::math::EulerToQuaternion_6e91c0);

#endif
