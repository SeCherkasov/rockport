#pragma once

namespace nfs::runtime {
// Transport the sign bit while preserving the remaining double words.
class DoubleSign {
public:
    static double Copy(double magnitude, double sign) __attribute__((noipa));
    static double Flip(double value) __attribute__((noipa));
};
}  // namespace nfs::runtime
