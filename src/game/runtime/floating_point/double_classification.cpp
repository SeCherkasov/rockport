#include "game/runtime/floating_point/double_classification.h"
#include "game/runtime/floating_point/double_exponent.h"

namespace nfs::runtime {
namespace {
union DoubleBits {
    double number;
    unsigned word[2];
};
static_assert(sizeof(DoubleBits) == 8);

// Preserve the native special-value handoff through an x87 QWORD.
double Quieted(double value) {
    double result;
    __asm__("fldl %1\n\tfstpl %0" : "=m"(result) : "m"(value));
    return result;
}
}  // namespace

// 0x007CA190. Only the exponent field determines finiteness.
int DoubleClassification::IsFinite(double value) {
    DoubleBits bits;
    bits.number = value;
    return ((bits.word[1] >> 16) & 0x7ff0u) == 0x7ff0u ? 0 : 1;
}

// 0x007CA1F0. Preserve the CRT class masks and signed zero/subnormal paths.
int DoubleClassification::Classify(double value) {
    DoubleBits bits;
    bits.number = value;
    const unsigned top = bits.word[1] >> 16;

    if ((top & 0x7ff0u) == 0x7ff0u) {
        DoubleBits quiet;
        quiet.number = Quieted(value);
        switch (::nfs::runtime::DoubleExponent::ClassifyBits(quiet.word[0], quiet.word[1])) {
            case 1:
                return 0x200;
            case 2:
                return 0x004;
            case 3:
                return 0x002;
            default:
                return 0x001;
        }
    }

    const bool negative = (top & 0x8000u) != 0u;
    if ((top & 0x7ff0u) == 0u &&
        ((bits.word[1] << 12) != 0u || bits.word[0] != 0u)) {
        return negative ? 0x010 : 0x080;
    }
    if (value == 0.0) {
        return negative ? 0x020 : 0x040;
    }
    return negative ? 0x008 : 0x100;
}

}  // namespace nfs::runtime
