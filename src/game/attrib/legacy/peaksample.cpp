#include "game/attrib/instances/attrib.h"

#include "core/hook.h"
#include "core/original.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
unsigned NFS_THISCALL ArrayGetCount(const Array* array);
}  // namespace nfs::attrib



// One body: 0x0066C3A0, the largest sample of a curve and where along the
// curve it sits.
//
// The curve is the array hanging off +0x08 of the first argument, and the
// three floats it carries at +0x54, +0x58 and +0x5C are the ones
// weightedsamples.cpp already names on the same object: +0x5C where the run
// starts, +0x54 where it ends, +0x58 the hard stop.  The elements are dwords
// beginning eight bytes into the array, which is why the offset the loop
// carries starts at eight and steps by four.
//
// The count is asked of Attrib_ArrayGetCount rather than kept, and asked
// again on every pass -- three times a pass, in fact: once for the bound that
// decides whether the element exists, once for the loop's own condition, and
// once more before the loop is entered at all.  That is what the original
// does and it is reproduced, because the array can be reallocated under a
// walk and the answer is not ours to cache.
//
// An index past the end does not end the walk: it takes the shared default of
// the same width instead, which reads as zero and therefore never wins.
//
// Two things about the arithmetic are worth writing down.  The divisor is
// `count - 1` taken through `fild`, and the original guards it with the
// unsigned fix-up at 0x00891214 -- which cannot fire, because
// Attrib_ArrayGetCount answers sixteen bits and the branch above has already
// established the count is above one.  It is left out for that reason and no
// other.  And the clamps at the end are two different flag tests over the same
// pair of values, so they are written apart:
//
//   * 0x0066C48F is `test ah,0x5` with `jp`, comparing the cursor against the
//     hard stop.  "Greater", "equal" and "unordered" all go one way, so the
//     cursor is kept only on a strict, ordered less-than: `!(cursor < stop)`
//     takes the stop, and a NaN cursor takes the stop too;
//   * 0x0066C4A2 is `test ah,0x41` with `jne`, comparing the start against the
//     cursor the other way round.  That is a plain jump on ZF and only a
//     strict "greater" falls through, so it is `start > cursor` with a NaN
//     leaving the cursor where it is.
//
// The same asymmetry runs through the search: `test ah,0x41` with `jne` at
// 0x0066C415 keeps a sample only when it is strictly above the best so far,
// so a NaN sample is skipped rather than taken.

namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using ArrayGetCountFn = decltype(::nfs::attrib::ArrayGetCount);

// 0x0066C3A0, cdecl, two stack arguments, bare `ret`.  The answer is the
// largest sample, in st(0); the cursor is written through the second
// argument.
float PeakSampleAndCursor_66c3a0(void* source, float* cursor) {
    const unsigned count = ::nfs::Named<ArrayGetCountFn>(&::nfs::attrib::ArrayGetCount)(
        static_cast<Array*>(At<void*>(source, 0x08u)));

    if (count == 0) {
        // `mov DWORD PTR [eax],edi` with edi zeroed, and the answer is the
        // constant zero at 0x00890968 rather than the slot.  Both are the
        // same four bytes, and writing the cursor as a float here keeps the
        // one place from being reached through two types.
        *cursor = 0.0f;
        return 0.0f;
    }

    float best = 0.0f;
    unsigned best_index = 0;

    if (::nfs::Named<ArrayGetCountFn>(&::nfs::attrib::ArrayGetCount)(static_cast<Array*>(At<void*>(
        source, 0x08u))) != 0) {
        unsigned index = 0;
        unsigned offset = 8;
        do {
            void* const array = At<void*>(source, 0x08u);

            const float* sample;
            if (index < ::nfs::Named<ArrayGetCountFn>(&::nfs::attrib::ArrayGetCount)(
                static_cast<Array*>(array))) {
                sample = reinterpret_cast<const float*>(
                    static_cast<unsigned char*>(array) + offset);
            } else {
                sample = static_cast<const float*>(DefaultValuePtr(4));
            }

            if (*sample > best) {
                best = *sample;
                best_index = index;
            }

            ++index;
            offset += 4;
        } while (index < ::nfs::Named<ArrayGetCountFn>(&::nfs::attrib::ArrayGetCount)(
                             static_cast<Array*>(At<void*>(source, 0x08u))));
    }

    void* const array = At<void*>(source, 0x08u);
    const float start = At<float>(array, 0x5cu);
    *cursor = start;

    if (count > 1) {
        const long double along =
            static_cast<long double>(static_cast<int>(best_index)) /
            static_cast<int>(count - 1u);
        // `fstp DWORD PTR [ecx]` at 0x0066C474: the product is built at the
        // register stack's width and rounded only as it lands.
        volatile float rounded = static_cast<float>(
            along * (static_cast<long double>(At<float>(array, 0x54u)) -
                     At<float>(array, 0x5cu)) +
            start);
        *cursor = rounded;
    }

    void* const again = At<void*>(source, 0x08u);
    const float stop = At<float>(again, 0x58u);
    const float floor_of = At<float>(again, 0x5cu);

    float chosen = *cursor;
    if (!(chosen < stop)) { chosen = stop; }
    if (floor_of > chosen) { chosen = floor_of; }
    *cursor = chosen;

    return best;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0066c3a0, nfs::attrib::PeakSampleAndCursor_66c3a0);
NFS_DIAGNOSTIC_CODE(0x0066c3a0, nfs::attrib::PeakSampleAndCursor_66c3a0);
