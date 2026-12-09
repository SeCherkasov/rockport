#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// The thirty-first slice of the band.
//
// One source weighed against a point. A source that does not say one at seven
// is passed over; one further away than its outer reach is passed over too. The
// weight is one inside the inner reach and falls off to nought at the outer,
// and there are three things that can be done with it, chosen by the two bytes
// at four and five.
//
// A source whose byte at four is two or three goes into the caller's list along
// with its weight, and nothing else happens. A source whose byte at four is
// nought has its three colour bytes unpacked, and then the byte at five decides:
// a five of two appends the weighted colour to the running buffer and adds the
// weight to the running total, and anything else keeps only the nearest source
// so far, written unweighted.
//
// The three distances are taken to the stack and squared there, so the squared
// distance is worked out at full width and rounded once. The reaches are
// squared the same way, but the inner one is never stored, so the test against
// it is made at a wider precision than the test against the outer.
//
// The three colour bytes are widened the way MSVC widens an unsigned word, with
// a conditional two to the thirty-second that can never fire for a byte. The
// first of the three stays on the stack while the other two go through floats.

namespace nfs::math {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(self) + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline long double Absolute(long double value) {
    long double result;
    __asm__("fabs" : "=t"(result) : "0"(value));
    return result;
}

inline long double Wide(float value) { return value; }

// The unsigned-to-float widening MSVC emits: a signed load and a conditional
// two to the thirty-second.
inline long double FromUnsignedInt(int value) {
    long double result = value;
    if (value < 0) { result += Constant(NFS_AT_INT(sharedUnsigned32WrapFloat)); }
    return result;
}

}  // namespace

// The stand runs it against the original on five hundred and ninety-eight
// dispositions and converged on the first attempt once the harness had been
// taught two things about pointer slots -- a cursor both sides advance by the
// same step, and a pointer into the arena the body writes itself. Neither was
// a fault of this body.
//
// Two of the comparisons written here as a negated `<` the stand holds, each
// measured by putting the plain form back: the outer radius gives twenty-four
// mismatched runs and the nearest-so-far gives ten. Two it does not hold. The
// threshold before the total is accumulated parts from `<=` only on a
// not-a-number, and the guard above it has already returned by then for every
// input that could make one. And the width of the first channel makes no
// difference at all: it comes off a byte, so every value it can take is exact
// in four bytes and the wide copy is the same number. Both rest on the
// disassembly.
//
// One source against a point, with whatever the source's two kind bytes call
// for. The list is only touched by the first of the three ways.
void GatherNearbyEmitter(void* list, void* owner, const void* record,
                         float lead, float across, float through) {
    if (At<unsigned char>(record, 0x07) != 1) { return; }

    const long double leadGap =
        Absolute(lead - Wide(At<float>(record, 0x10)));
    const unsigned mode = At<unsigned char>(record, 0x04);
    const long double acrossGap =
        Absolute(across - Wide(At<float>(record, 0x14)));
    const long double throughGap =
        Absolute(through - Wide(At<float>(record, 0x18)));

    const float reach = At<float>(record, 0x1c);
    const float outerSquared = reach * Wide(reach);

    const float distanceSquared =
        (throughGap * throughGap + acrossGap * acrossGap) + leadGap * leadGap;

    if (!(distanceSquared < outerSquared)) { return; }

    const float inner = At<float>(record, 0x30);
    const unsigned kind = At<unsigned char>(record, 0x05);
    const long double innerSquared = inner * Wide(inner);

    float amount = 1.0f;
    if (distanceSquared > innerSquared) {
        amount = Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) - (distanceSquared - innerSquared) /
                                            (outerSquared - innerSquared);
    }

    if (mode != 0) {
        if (mode != 2 && mode != 3) { return; }

        const int count = At<int>(owner, 0xc8);
        if (count >= 0x18) { return; }

        At<const void*>(list, static_cast<unsigned>(count) * 4) = record;
        At<float>(list, static_cast<unsigned>(At<int>(owner, 0xc8)) * 4 + 0x60) =
            amount;
        At<int>(owner, 0xc8) = At<int>(owner, 0xc8) + 1;
        return;
    }

    const unsigned packed = At<unsigned>(record, 0x0c);
    const long double firstChannel =
        FromUnsignedInt(static_cast<int>(packed & 0xffu));
    const float secondChannel =
        FromUnsignedInt(static_cast<int>((packed >> 8) & 0xffu));
    const float thirdChannel =
        FromUnsignedInt(static_cast<int>((packed >> 16) & 0xffu));

    if (kind == 2) {
        char* const cursor = At<char*>(owner, 0xb4);
        if (reinterpret_cast<unsigned>(cursor) >=
            reinterpret_cast<unsigned>(At<char*>(owner, 0xb8))) {
            return;
        }

        At<float>(cursor, 0x00) = firstChannel * Wide(amount);
        At<float>(At<char*>(owner, 0xb4), 0x04) = secondChannel * Wide(amount);
        At<float>(At<char*>(owner, 0xb4), 0x08) = thirdChannel * Wide(amount);
        At<float>(At<char*>(owner, 0xb4), 0x0c) =
            At<float>(record, 0x2c) * Wide(amount);

        if (!(amount > Constant(NFS_AT_INT(sharedFloatZero)))) { return; }

        const long double total = amount + Wide(At<float>(owner, 0xbc));
        At<char*>(owner, 0xb4) = At<char*>(owner, 0xb4) + 0x10;
        At<float>(owner, 0xbc) = total;
        return;
    }

    if (!(distanceSquared < At<float>(owner, 0xc0))) { return; }

    At<float>(At<void*>(owner, 0xb0), 0x00) = firstChannel;
    At<float>(At<void*>(owner, 0xb0), 0x04) = secondChannel;
    At<float>(At<void*>(owner, 0xb0), 0x08) = thirdChannel;
    At<unsigned>(At<void*>(owner, 0xb0), 0x0c) = At<unsigned>(record, 0x2c);
    At<float>(owner, 0xc0) = distanceSquared;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x004fc020, nfs::math::GatherNearbyEmitter);
NFS_DIAGNOSTIC_CODE(0x004fc020, nfs::math::GatherNearbyEmitter);
