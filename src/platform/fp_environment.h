#pragma once

#if defined(__x86_64__)
#include <xmmintrin.h>
#endif

namespace nfs::platform {

enum class NativeFpPrecision : unsigned { Single, Double };
#if defined(__x86_64__)
// This selects ordinary float or double algorithms at their entry boundary.
// One out-of-line owner keeps DLL callers and kernels on the same TLS state.
NativeFpPrecision CurrentPrecision() noexcept;
void SetPrecision(NativeFpPrecision precision) noexcept;
#endif

// The compute queue transports the submitting thread's arithmetic controls.
// AMD64 masks/rounding use MXCSR; the recorded width selects native kernels.
struct NativeFpMode {
#if !defined(__x86_64__)
    unsigned short control = 0;
#endif
    unsigned mxcsr = 0;
#if defined(__x86_64__)
    NativeFpPrecision precision = NativeFpPrecision::Double;
#endif
    bool operator==(const NativeFpMode&) const = default;

#if defined(__x86_64__)
    static NativeFpMode Capture() noexcept;
    bool ExceptionsMasked() const noexcept;
    NativeFpMode WithoutStatus() const noexcept;
    NativeFpMode WithMaskedExceptions() const noexcept;
    void Apply() const noexcept;
    static void ApplyDeviceMode() noexcept;
#else
    static NativeFpMode Capture() noexcept {
        NativeFpMode result;
        asm volatile("fnstcw %0; stmxcsr %1" : "=m"(result.control), "=m"(result.mxcsr));
        return result;
    }
    bool ExceptionsMasked() const noexcept {
        if ((control & 0x3fu) != 0x3fu) return false;
        return (mxcsr & 0x1f80u) == 0x1f80u;
    }
    NativeFpMode WithoutStatus() const noexcept {
        auto result = *this;
        result.mxcsr &= ~0x3fu;
        return result;
    }
    NativeFpMode WithMaskedExceptions() const noexcept {
        auto result = *this;
        result.control = static_cast<unsigned short>(result.control | 0x3fu);
        result.mxcsr |= 0x1f80u;
        return result;
    }
    void Apply() const noexcept {
        asm volatile("fldcw %0; ldmxcsr %1" : : "m"(control), "m"(mxcsr) : "memory");
    }
    static void ApplyDeviceMode() noexcept {
        unsigned short word;
        asm volatile("fnstcw %0" : "=m"(word));
        word = static_cast<unsigned short>((word & ~0x0f00u) | 0x003fu);
        asm volatile("fldcw %0" : : "m"(word) : "memory");
    }
#endif
};

} // namespace nfs::platform
