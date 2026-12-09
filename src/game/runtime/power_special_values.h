#pragma once

namespace nfs::runtime {
// The exceptional-value branch of the x87 power function.
class PowerSpecialValues final {
public:
    static int Evaluate(double base, double exponent, double* result);

private:
    static int InfiniteExponent(double magnitude, bool negative, double* result);
    static void InfiniteBase(double exponent, bool negative, double* result);
};
}  // namespace nfs::runtime
