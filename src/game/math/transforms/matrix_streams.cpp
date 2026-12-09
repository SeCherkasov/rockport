#include "game/math/calculation.h"
#include "game/math/transforms/transform.h"

namespace nfs::math {

void Matrix4::TransformPoints3To4(unsigned count, const float* source,
                                 float* result) const {
    WithPrecision([&]<class Real> {
    const auto* matrix = reinterpret_cast<const volatile float*>(this);
    const volatile float* input = source;
    volatile float* output = result;
    while (count != 0) {
        // 493400..493473 reloads each source component after the previous
        // output store. Capturing XYZ together would change overlapping spans.
        Real value = static_cast<Real>(matrix[8]) * input[2];
        value += static_cast<Real>(matrix[0]) * input[0];
        value += static_cast<Real>(input[1]) * matrix[4];
        output[0] = static_cast<float>(value + matrix[12]);
        for (unsigned column = 1; column != 4; ++column) {
            value = static_cast<Real>(matrix[8 + column]) * input[2];
            value += static_cast<Real>(matrix[4 + column]) * input[1];
            value += static_cast<Real>(matrix[column]) * input[0];
            output[column] = static_cast<float>(value + matrix[12 + column]);
        }
        input += 3;
        output += 4;
        --count;
    }
    });
}

void Matrix4::TransformPoints4To3(unsigned count, const float* source,
                                 float* result) const {
    WithPrecision([&]<class Real> {
    const auto* matrix = reinterpret_cast<const volatile float*>(this);
    const volatile float* input = source;
    volatile float* output = result;
    while (count != 0) {
        // Keep the three distinct native sums in the submitted arithmetic
        // width, followed by each original binary32 publication.
        Real value = static_cast<Real>(input[2]) * matrix[8];
        value += static_cast<Real>(matrix[12]) * input[3];
        value += static_cast<Real>(matrix[4]) * input[1];
        value += static_cast<Real>(matrix[0]) * input[0];
        output[0] = static_cast<float>(value);

        value = static_cast<Real>(matrix[13]) * input[3];
        value += static_cast<Real>(matrix[9]) * input[2];
        value += static_cast<Real>(matrix[1]) * input[0];
        value += static_cast<Real>(input[1]) * matrix[5];
        output[1] = static_cast<float>(value);

        value = static_cast<Real>(matrix[2]) * input[0];
        value += static_cast<Real>(matrix[6]) * input[1];
        value += static_cast<Real>(input[2]) * matrix[10];
        value += static_cast<Real>(input[3]) * matrix[14];
        output[2] = static_cast<float>(value);
        input += 4;
        output += 3;
        --count;
    }
    });
}

}  // namespace nfs::math
