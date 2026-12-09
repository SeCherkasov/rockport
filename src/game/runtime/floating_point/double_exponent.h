#pragma once

namespace nfs::runtime {
// Double exponent fields and the normal/subnormal decomposition protocol.
class DoubleExponent {
public:
    static double Replace(double value, int power) __attribute__((noipa));
    // Native classification reads raw words; it must not quiet a signaling NaN.
    static int ClassifyBits(unsigned low, unsigned high);
    static double Split(double value, int* exponent) __attribute__((noipa));
};
}  // namespace nfs::runtime
