#pragma once

#include "platform/fp_environment.h"

namespace nfs::platform::render::detail {

inline void ApplyDeviceFpMode() noexcept {
    // Device startup establishes the accepted game arithmetic environment:
    // single precision, nearest rounding and masked exceptions.
    NativeFpMode::ApplyDeviceMode();
}

// Keep driver-generated FP exceptions inside the native renderer. MinGW's
// feholdexcept only clears flags and its CRT-encoded fenv_t is not a raw save
// of x87 control/status and MXCSR. Preserve the game's rounding and precision.
class ScopedNativeFpEnvironment final {
#if !defined(__x86_64__)
    alignas(4) unsigned char savedX87_[28];
    unsigned savedMxcsr_;
#else
    NativeFpMode savedMode_;
#endif
public:
    ScopedNativeFpEnvironment() noexcept {
#if defined(__x86_64__)
        savedMode_ = NativeFpMode::Capture();
        _mm_setcsr((savedMode_.mxcsr | 0x1f80u) & ~0x3fu);
#else
        // FNSTENV also masks all six x87 exceptions; FNCLEX clears their flags.
        // Clobber every x87 stack slot so GCC spills live float arguments before
        // saving TOP/tag, and cannot restore a stack entry consumed by the call.
        asm volatile("stmxcsr %0; fnstenv %1; fnclex"
                     : "=m"(savedMxcsr_), "=m"(savedX87_)
                     : : "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
        const unsigned heldMxcsr=(savedMxcsr_ | 0x1f80u) & ~0x3fu;
        if (heldMxcsr != savedMxcsr_) {
            asm volatile("ldmxcsr %0" : : "m"(heldMxcsr) : "memory");
        }
        asm volatile("" : : : "memory");
#endif
    }
    ~ScopedNativeFpEnvironment() noexcept {
#if defined(__x86_64__)
        savedMode_.Apply();
#else
        // Restore flags as well as masks; do not merge exceptions from native
        // rendering into the game's environment or execute a waiting FP opcode.
        asm volatile("ldmxcsr %0; fldenv %1"
                     : : "m"(savedMxcsr_), "m"(savedX87_)
                     : "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
#endif
    }
    ScopedNativeFpEnvironment(const ScopedNativeFpEnvironment&)=delete;
    ScopedNativeFpEnvironment& operator=(const ScopedNativeFpEnvironment&)=delete;
};

}  // namespace nfs::platform::render::detail
