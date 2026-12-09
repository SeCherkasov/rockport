#include "game/runtime/floating_point/double_sign.h"

namespace nfs::runtime {
namespace {
union DoubleBits {
    double number;
    unsigned word[2];
};
static_assert(sizeof(DoubleBits) == 8);
}  // namespace

// 0x007C9CB0. The magnitude of the first argument with the sign of the second.
// The low half goes across untouched and only the top bit of the high half
// comes from the second argument; the second argument's low half is never read.
double DoubleSign::Copy(double magnitude, double sign) {
    DoubleBits value;
    DoubleBits source;
    value.number = magnitude;
    source.number = sign;
    DoubleBits result;
    result.word[0] = value.word[0];
    result.word[1] =
        (value.word[1] & 0x7fffffffu) | (source.word[1] & 0x80000000u);
    return result.number;
}

// 0x007C9CE0. The same shape with the argument standing in for both halves,
// which turns the copy into a flip: the sign taken is the complement of the
// sign that is there.
double DoubleSign::Flip(double value) {
    DoubleBits bits;
    bits.number = value;
    DoubleBits result;
    result.word[0] = bits.word[0];
    result.word[1] =
        (bits.word[1] & 0x7fffffffu) | (~bits.word[1] & 0x80000000u);
    return result.number;
}

}  // namespace nfs::runtime
