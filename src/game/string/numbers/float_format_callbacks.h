#pragma once

#include <cstddef>

namespace nfs::str::numbers {

// The six slots published in order by floating-point initialization.
struct FloatFormatCallbacks {
    using Convert = char*(const unsigned* value, char* text, int format,
                          int precision, int capitals);
    using Adjust = void(char* text);
    using Assign = void(int isDouble, unsigned* target, const char* text);
    using Sign = int(const double* value);

    Convert* volatile convert;
    Adjust* volatile stripTrailingZeros;
    Assign* volatile assignText;
    Adjust* volatile ensureDecimalPoint;
    Sign* volatile isNonnegative;
    Convert* volatile convertAlias;
};
static_assert(sizeof(FloatFormatCallbacks) == 0x18);
static_assert(offsetof(FloatFormatCallbacks, stripTrailingZeros) == 0x04);
static_assert(offsetof(FloatFormatCallbacks, assignText) == 0x08);
static_assert(offsetof(FloatFormatCallbacks, ensureDecimalPoint) == 0x0c);
static_assert(offsetof(FloatFormatCallbacks, isNonnegative) == 0x10);
static_assert(offsetof(FloatFormatCallbacks, convertAlias) == 0x14);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern FloatFormatCallbacks floatFormatCallbacks;
#endif

inline const FloatFormatCallbacks& FormatterCallbacks() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return floatFormatCallbacks;
#else
    return *reinterpret_cast<const FloatFormatCallbacks*>(0x009068d0u);
#endif
}

}  // namespace nfs::str::numbers
