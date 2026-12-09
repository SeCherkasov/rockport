#include "game/runtime/floating_point_environment.h"
#if defined(__x86_64__)
#include <xmmintrin.h>
#include "platform/fp_environment.h"
#else
#include "game/string/numbers/float_text.h"
#endif
#include <cstddef>

namespace nfs::runtime {
struct __attribute__((may_alias)) FloatingPointControlArguments {
    unsigned value;
    unsigned mask;
};
static_assert(sizeof(FloatingPointControlArguments) == 8);
static_assert(offsetof(FloatingPointControlArguments, mask) == 4);

unsigned FloatingPointEnvironment::ControlFlags(unsigned control) {
    const unsigned word = control & 0xffffu;
    unsigned flags = 0;
    if ((word & 0x1u) != 0) {
        flags |= 0x10u;
    }
    if ((word & 0x4u) != 0) {
        flags |= 0x8u;
    }
    if ((word & 0x8u) != 0) {
        flags |= 0x4u;
    }
    if ((word & 0x10u) != 0) {
        flags |= 0x2u;
    }
    if ((word & 0x20u) != 0) {
        flags |= 0x1u;
    }
    if ((word & 0x2u) != 0) {
        flags |= 0x80000u;
    }

    const unsigned rounding = word & 0xc00u;
    if (rounding == 0x800u) {
        flags |= 0x200u;
    } else if (rounding == 0x400u) {
        flags |= 0x100u;
    } else if (rounding == 0xc00u) {
        flags |= 0x300u;
    }

    const unsigned precision = word & 0x300u;
    if (precision == 0x0u) {
        flags |= 0x20000u;
    } else if (precision == 0x200u) {
        flags |= 0x10000u;
    }

    if ((word & 0x1000u) != 0) {
        flags |= 0x40000u;
    }
    return flags;
}

unsigned short FloatingPointEnvironment::ControlWord(unsigned flags) {
    unsigned control = 0;
    if ((flags & 0x10u) != 0) {
        control |= 0x1u;
    }
    if ((flags & 0x8u) != 0) {
        control |= 0x4u;
    }
    if ((flags & 0x4u) != 0) {
        control |= 0x8u;
    }
    if ((flags & 0x2u) != 0) {
        control |= 0x10u;
    }
    if ((flags & 0x1u) != 0) {
        control |= 0x20u;
    }
    if ((flags & 0x80000u) != 0) {
        control |= 0x2u;
    }

    const unsigned rounding = flags & 0x300u;
    if (rounding == 0x300u) {
        control |= 0xc00u;
    } else if (rounding == 0x200u) {
        control |= 0x800u;
    } else if (rounding == 0x100u) {
        control |= 0x400u;
    }

    const unsigned precision = flags & 0x30000u;
    if (precision == 0x0u) {
        control |= 0x300u;
    } else if (precision == 0x10000u) {
        control |= 0x200u;
    }

    if ((flags & 0x40000u) != 0) {
        control |= 0x1000u;
    }
    return static_cast<unsigned short>(control);
}

#if defined(__x86_64__)
unsigned FloatingPointEnvironment::Control(unsigned value, unsigned mask) {
    const unsigned current = _mm_getcsr();
    // MXCSR carries masks/rounding; the width selects native float/double
    // algorithms. Neither setting aliases the unrelated FTZ/DAZ flags.
    const unsigned precision = ::nfs::platform::CurrentPrecision() ==
        ::nfs::platform::NativeFpPrecision::Single ? 0u : 0x200u;
    const unsigned held = ControlFlags(((current >> 7) & 0x3fu) |
                                       ((current >> 3) & 0xc00u) | precision);
    const unsigned selected = mask & 0xb031fu;
    const unsigned result = (held & ~selected) | (value & selected);
    const unsigned word = ControlWord(result);
    const unsigned updated = (current & ~(0x1f80u | 0x6000u)) |
                             ((word & 0x3fu) << 7) | ((word & 0xc00u) << 3);
    _mm_setcsr(updated);
    ::nfs::platform::SetPrecision((result & 0x30000u) == 0x20000u
        ? ::nfs::platform::NativeFpPrecision::Single
        : ::nfs::platform::NativeFpPrecision::Double);
    return (result & 0x8031fu) | (::nfs::platform::CurrentPrecision() ==
        ::nfs::platform::NativeFpPrecision::Single ? 0x20000u : 0x10000u);
}
#else
__attribute__((noipa)) unsigned FloatingPointEnvironment::ControlIncoming(
    const volatile FloatingPointControlArguments& input) {
    unsigned short word;
    // FSTCW may deliver a pending exception before either actual argument read.
    asm volatile("fstcw %0" : "=m"(word) : : "memory");
    const unsigned held = ControlFlags(word);
    const unsigned value = input.value;
    const unsigned selected = value & input.mask;
    const unsigned retained = ~input.mask & held;
    const unsigned result = selected | retained;
    const unsigned short written = ControlWord(result);
    asm volatile("fldcw %0" : : "m"(written) : "memory");
    return result;
}
#endif

unsigned FloatingPointEnvironment::ControlWithoutDenormal(unsigned value, unsigned mask) {
    return Control(value, mask & 0xfff7ffffu);
}

void FloatingPointEnvironment::UseDoublePrecision() {
    // Change the x87 precision to 53 bits and retain the other flags.
    ControlWithoutDenormal(0x10000u, 0x30000u);
}

void FloatingPointEnvironment::InitializeRuntime(int flags) {
#if defined(__x86_64__)
    // The old callback installation belongs to the unported CRT formatting
    // layer. Startup's PC53 selects ordinary double algorithms.
    // x87 arithmetic preserves subnormals independently of MXCSR. Native SSE2
    // consumers need DAZ/FTZ cleared explicitly to retain gradual underflow.
    if (flags != 0) UseDoublePrecision();
    _mm_setcsr(_mm_getcsr() & ~0x807fu);
#else
    str::numbers::FloatText::InstallCallbacks();
    if (flags != 0) UseDoublePrecision();
    asm volatile("fnclex");
#endif
}
} // namespace nfs::runtime
