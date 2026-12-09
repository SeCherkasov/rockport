#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/runtime/floating_point/double_exponent.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::runtime {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
}  // namespace

// 0x007D9D20. Rebuild a double with a given exponent field: the sign and the
// top four mantissa bits stay, the eleven bits of the exponent become
// `power + 0x3FE`.
//
// The write is one sixteen-bit store of `(hi & 0x800F) | ((power + 0x3FE) <<
// 4)`, and the shifted value is NOT masked to eleven bits first. A power whose
// biased form reaches 0x800 lands its top bit on the sign. That is what the
// original does and it is why the mask below is 0xFFFF and not 0x7FF0.
double DoubleExponent::Replace(double value, int power) {
    union {
        double number;
        unsigned short word[4];
    } bits;
    bits.number = value;
    const unsigned biased = static_cast<unsigned>(power) + 0x3feu;
    bits.word[3] = static_cast<unsigned short>((bits.word[3] & 0x800fu) |
                                               ((biased << 4) & 0xffffu));
    return bits.number;
}

// 0x007D9DF0. The argument is one double on the stack; it is taken here as its
// two halves so that nothing in our code goes through the x87 -- an `fld`/`fstp`
// pair would quiet a signalling NaN and the answer would change from 4 to 3.
//
// 1 = +INF, 2 = -INF, 3 = quiet NaN, 4 = signalling NaN, 0 = everything else.
int DoubleExponent::ClassifyBits(unsigned low, unsigned high) {
    if (high == 0x7ff00000u && low == 0u) {
        return 1;
    }
    if (high == 0xfff00000u && low == 0u) {
        return 2;
    }
    // `movzx eax,WORD PTR [ebp+0xe]` -- the top word of the high half: the
    // exponent plus the leading bit of the mantissa.
    const unsigned tag = (high >> 16) & 0x7ff8u;
    if (tag == 0x7ff8u) {
        return 3;
    }
    if (tag == 0x7ff0u && ((high << 13) != 0u || low != 0u)) {
        return 4;
    }
    return 0;
}

// 0x007D9E70. The mantissa and the exponent, the way `frexp` splits them:
// the answer lies in [0.5, 1) and the exponent goes out through the pointer.
//
// Zero answers zero and an exponent of zero. A denormal has no exponent of its
// own, so the bits are shifted up until the hidden bit appears -- one step per
// unit of exponent, starting at the smallest a double has -- and the sign is
// put back by hand afterwards. Everything else reads its exponent straight out
// of the field.
double DoubleExponent::Split(double value, int* exponent) {
    double mantissa;
    int    power;
    if (value == Global<const double>(NFS_AT(sharedDoubleZero))) {
        mantissa = Global<const double>(NFS_AT(sharedDoubleZero));
        power = 0;
    } else {
        unsigned words[2];
        __builtin_memcpy(words, &value, sizeof words);
        if (((words[1] >> 16) & 0x7ff0u) == 0 &&
            ((words[1] << 12) != 0 || words[0] != 0)) {
            power = -1021;
            const int negative =
                (value < Global<const double>(NFS_AT(sharedDoubleZero))) ? 1 : 0;
            while ((((words[1] >> 16) & 0x10u)) == 0) {
                words[1] <<= 1;
                if ((words[0] & 0x80000000u) != 0) {
                    words[1] |= 1u;
                }
                words[0] <<= 1;
                power -= 1;
            }
            words[1] &= 0xffefffffu;
            if (negative != 0) {
                words[1] |= 0x80000000u;
            }
            double shifted;
            __builtin_memcpy(&shifted, words, sizeof words);
            mantissa = ::nfs::runtime::DoubleExponent::Replace(shifted, 0);
        } else {
            mantissa = ::nfs::runtime::DoubleExponent::Replace(value, 0);
            power = static_cast<int>(((words[1] >> 16) & 0x7ff0u) >> 4) - 0x3fe;
        }
    }
    *exponent = power;
    return mantissa;
}

}  // namespace nfs::runtime
