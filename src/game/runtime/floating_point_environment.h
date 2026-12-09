#pragma once

namespace nfs::runtime {
struct FloatingPointControlArguments;

// Flag words retain the CRT mask/rounding encoding. AMD64 uses MXCSR for
// masks/rounding and selects float/double kernels for PC24/PC53; the old
// infinity control has no native effect.
class FloatingPointEnvironment final {
public:
    static unsigned Control(unsigned value, unsigned mask);
    static unsigned ControlWithoutDenormal(unsigned value, unsigned mask);
    static void UseDoublePrecision();
    static void InitializeRuntime(int flags);
    static unsigned ControlFlags(unsigned word);
    static unsigned short ControlWord(unsigned flags);
private:
    static unsigned ControlIncoming(const volatile FloatingPointControlArguments& input);
};
} // namespace nfs::runtime
