#pragma once

namespace nfs::runtime {
// Classifies a double exponent under the current x87 rounding mode.
class FloatingInteger final {
public:
    // 0: non-integral or excluded class; 1: odd; 2: even.
    static int Classify(double value);

private:
    static bool IsIntegral(double value);
    static bool IsEven(double value);
};
}  // namespace nfs::runtime
