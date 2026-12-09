#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
// The offset is signed on purpose: the base index of an interpolated reading
// is whatever `fistp` produced, and the original indexes with it even when it
// came out below zero.
template <class T>
inline T& At(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
inline long double Wide(float value) { return value; }
inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}
// Rounding the original forces with `fst`/`fstp` into memory it reads back.
// A named `float` is not enough at -O3: GCC keeps the wide value alongside
// the store and goes on computing with it.
inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}
// The original converts with `fistp` under the running control word -- to
// nearest, not toward zero -- so a cast would round the other way on a tie
// and on every negative fraction.
inline int RoundToInt(float value) {
    int result = 0;
    __asm__ volatile("fistpl %0" : "=m"(result) : "t"(value) : "st");
    return result;
}
}  // namespace

// 0x00819CC6.  One reading of a keyed curve, cached against the key it was
// last asked for.
//
// The cursor is four words: the table at +0x00, the key of the previous
// reading at +0x04, the answer of that reading at +0x08 and the key being
// asked for at +0x0C.  Equal keys return the cached answer untouched, which
// is the whole point of the object -- the callers ask far more often than
// the key moves.
//
// The table carries its element kind in a byte at +0x00 (2 short, 1 byte,
// anything else word), the element count at +0x02, the key of the first
// element at +0x04 and of the last at +0x08, the key step at +0x0C and the
// elements themselves from +0x10.  The key is clamped into [first, last]
// before it becomes an offset, so a curve answers its end values outside its
// own span rather than running off the array.
//
// Step exactly 1.0 (0x0089096C) is the common case and is not interpolated at
// all: the offset is the index.  The comparison is `fucompp` read through
// `test ah,0x44` with `jp`, and on that mask only "equal" stands alone --
// greater, less and unordered share the other branch -- so plain `==` in C++
// lands the same way, a not-a-number step included.
//
// Off that step the offset scales into a fractional index, and both the
// scaled value and the value less a half (0x008933D4) pass through memory
// before they are used: `fst DWORD PTR [ebp-0x4]` at 0x00819D39 keeps the
// wide product on the stack but the *narrowed* copy is what the fraction is
// measured from at 0x00819D5A, while `fstp`/`fld` at 0x00819D42 narrows the
// halved value before `fistp` turns it into the base index.  Writing either
// as one wide expression changes the answer in the last place.
//
// The neighbour is the next element unless that would leave the table, in
// which case it is the last one -- a signed comparison against the count, so
// an empty table asks for element -1 exactly as the original does.
int SNDAEMSI_updatetable(void* cursor) {
    const int requested = At<int>(cursor, 0x0cu);
    if (requested == At<int>(cursor, 0x04u)) {
        return At<int>(cursor, 0x08u);
    }

    void* const table = At<void*>(cursor, 0x00u);
    At<int>(cursor, 0x04u) = requested;

    const int lower = At<int>(table, 0x04u);
    const int upper = At<int>(table, 0x08u);
    int clamped = upper;
    if (requested < lower) {
        clamped = lower;
    } else if (requested <= upper) {
        clamped = requested;
    }
    const int offset = clamped - lower;

    const unsigned char kind = At<unsigned char>(table, 0x00u);
    const float step = At<float>(table, 0x0cu);
    unsigned char* const elements =
        static_cast<unsigned char*>(table) + 0x10u;

    int answer = 0;
    if (step == Constant(NFS_AT(sharedUnitAndBaseInterface))) {
        if (kind == 2) {
            answer = At<short>(elements, offset * 2);
        } else if (kind == 1) {
            answer = At<signed char>(elements, offset);
        } else {
            answer = At<int>(elements, offset * 4);
        }
    } else {
        const long double scaled = static_cast<long double>(offset) * Wide(step);
        const float held = Narrow(scaled);
        const int base = RoundToInt(Narrow(scaled - Wide(Constant(NFS_AT(sharedGeneralHalf)))));

        const int count = At<unsigned short>(table, 0x02u);
        const int next = (base + 1 < count) ? base + 1 : count - 1;

        const long double fraction = Wide(held) - static_cast<long double>(base);

        long double first = 0.0L;
        long double second = 0.0L;
        if (kind == 2) {
            first = At<short>(elements, base * 2);
            second = At<short>(elements, next * 2);
        } else if (kind == 1) {
            first = At<signed char>(elements, base);
            second = At<signed char>(elements, next);
        } else {
            first = At<int>(elements, base * 4);
            second = At<int>(elements, next * 4);
        }

        answer = RoundToInt(Narrow((second - first) * fraction + first));
    }

    At<int>(cursor, 0x08u) = answer;
    return At<int>(cursor, 0x08u);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00819cc6, nfs::audio::SNDAEMSI_updatetable);
NFS_DIAGNOSTIC_CODE(0x00819cc6, nfs::audio::SNDAEMSI_updatetable);
