#include "platform/fp_environment.h"

namespace nfs::platform {

namespace {
thread_local NativeFpPrecision nativeFpPrecision = NativeFpPrecision::Double;
}

NativeFpPrecision CurrentPrecision() noexcept { return nativeFpPrecision; }
void SetPrecision(NativeFpPrecision precision) noexcept { nativeFpPrecision = precision; }

NativeFpMode NativeFpMode::Capture() noexcept {
    NativeFpMode result;
    result.mxcsr = _mm_getcsr();
    result.precision = CurrentPrecision();
    return result;
}

bool NativeFpMode::ExceptionsMasked() const noexcept {
    return (mxcsr & 0x1f80u) == 0x1f80u;
}

NativeFpMode NativeFpMode::WithoutStatus() const noexcept {
    auto result = *this;
    result.mxcsr &= ~0x3fu;
    return result;
}

NativeFpMode NativeFpMode::WithMaskedExceptions() const noexcept {
    auto result = *this;
    result.mxcsr |= 0x1f80u;
    return result;
}

void NativeFpMode::Apply() const noexcept {
    _mm_setcsr(mxcsr);
    SetPrecision(precision);
}

void NativeFpMode::ApplyDeviceMode() noexcept {
    // Successful device creation establishes nearest rounding and all masks.
    // Device creation selected x87 PC24. Kernels select float at entry.
    _mm_setcsr((_mm_getcsr() & ~0x6000u) | 0x1f80u);
    SetPrecision(NativeFpPrecision::Single);
}

} // namespace nfs::platform
