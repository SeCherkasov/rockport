#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/string/numbers/decimal_scale_factors.h"
#include "core/opaque.h"
#include "core/original.h"

namespace nfs::str::numbers {
namespace {

unsigned FactorBase(bool reciprocal) {
    return reinterpret_cast<unsigned>(reciprocal ? decimalScaleFactors.reciprocal
                                                 : decimalScaleFactors.positive);
}

}  // namespace

// Original entry: 0x007E6E60. Each base-eight digit selects a table factor.
void GuardedExtendedBinary::ScaleByPowerOfTen(GuardedExtendedBinary* value, int power, int keepGuard) {
    const unsigned cookie = runtime::StackCookie::Capture();
    // The native cursor begins before the array. Keep it as a wrapping
    // 32-bit address until a nonzero digit selects an actual factor.
    unsigned table = ::nfs::Opaque(FactorBase(false)) - 0x60u;
    if (power == 0) {
        runtime::StackCookie::Check(cookie);
        return;
    }
    if (power < 0) {
        // NEG32 wraps before the original arithmetic right shifts.
        power = static_cast<int>(0u - static_cast<unsigned>(power));
        table = ::nfs::Opaque(FactorBase(true)) - 0x60u;
    }
    if (keepGuard == 0) {
        value->WriteHalf(0, 0);
    }
    while (power != 0) {
        table += 0x54u;
        const int digit = power & 7;
        power >>= 3;
        if (digit == 0) {
            continue;
        }
        const auto* factor = reinterpret_cast<const GuardedExtendedBinary*>(table + static_cast<unsigned>(digit) * 0xcu);
        GuardedExtendedBinary scratch;
        if (factor->ReadHalf(0) >= 0x8000u) {
            scratch.words.low = factor->words.low;
            scratch.words.middle = factor->words.middle;
            scratch.words.high = factor->words.high;
            scratch.WriteWord(2, scratch.ReadWord(2) - 1);
            factor = &scratch;
        }
        value->Multiply(*factor);
    }
    runtime::StackCookie::Check(cookie);
}
}  // namespace nfs::str::numbers
