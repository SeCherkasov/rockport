#include "game/string/numbers/float_text.h"
#include "core/hook.h"

namespace nfs::str::numbers {
namespace {
template <class T> T Read(const void* value, unsigned offset) {
    T result;
    __builtin_memcpy(&result, static_cast<const unsigned char*>(value) + offset, sizeof result);
    return result;
}
}
void ExtendedBinary::Expand(ExtendedBinary* out, const void* value) {
    unsigned implicit = 0x80000000u;
    unsigned short packed = 0u;

    const unsigned short top = Read<unsigned short>(value, 6);
    short exponent = static_cast<short>((top & 0x7ff0u) >> 4);
    const unsigned short sign = static_cast<unsigned short>(top & 0x8000u);
    const unsigned mantissa_high = Read<unsigned>(value, 4) & 0xfffffu;
    const unsigned mantissa_low = Read<unsigned>(value, 0);

    const unsigned raw = static_cast<unsigned short>(exponent);
    if (raw == 0u) {
        if (mantissa_high == 0u && mantissa_low == 0u) {
            out->high = 0u;
            out->low = 0u;
            out->signExponent = 0u;
            return;
        }
        packed = static_cast<unsigned short>(exponent + 0x3c01);
        implicit = 0u;
    } else if (raw == 0x7ffu) {
        packed = 0x7fffu;
    } else {
        exponent = static_cast<short>(static_cast<unsigned short>(exponent) -
                                      0x3ffu);
        packed = static_cast<unsigned short>(exponent + 0x3fff);
    }

    out->high =
        (mantissa_high << 11) | implicit | (mantissa_low >> 21);
    out->low = mantissa_low << 11;

    while ((out->high & 0x80000000u) == 0u) {
        const unsigned carried =
            (out->low & 0x80000000u) != 0u ? 1u : 0u;
        out->high = (out->high << 1) | carried;
        out->low = out->low << 1;
        packed = static_cast<unsigned short>(packed - 1u);
    }

    out->signExponent = static_cast<unsigned short>(sign | packed);
}
}  // namespace nfs::str::numbers

NFS_DIAGNOSTIC_CODE(0x007dec30, nfs::str::numbers::ExtendedBinary::Expand);
