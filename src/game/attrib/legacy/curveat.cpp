#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
}  // namespace nfs::attrib



// 0x00672FE0 -- an attribute curve read at a point: the input is clamped, laid
// on the table's index range, and the two neighbouring samples are mixed.
//
// Cdecl, two arguments (the deepest incoming slot the body reads is [esp+0x14],
// the second), and the answer comes back on the register stack. It is not one
// width. The empty-table path answers with the image's zero, which is the same
// number narrow or wide; every other path ends `fmul` and `fadd` and hands over
// eighty bits. Declaring the return `float` would put a rounding in front of
// three returns that the original does not make, so it is `long double`.
//
// The record is the word at +0x8 of the argument, and the original re-reads it
// before each of the three calls to Attrib_ArrayGetCount rather than keeping
// it -- so does this. Three fields of the record are floats: +0x58 bounds the
// input above, +0x5C bounds it below and is also the left end of the range,
// and +0x54 is the right end. That +0x54 and +0x58 are two different fields is
// the original's, not a misreading: the clamp is made against +0x58 at
// 0x00672FEB and the division is by +0x54 at 0x0067304D.
//
// The two clamp guards are the two ends of the same question, and read one by
// one they are both plain. 0x0067300A is `test ah,0x5` with `jp`: the jump
// carries greater, equal and unordered, so the input survives only when it is
// genuinely below the upper bound and a not-a-number input takes that bound.
// 0x0067301D is `test ah,0x41` with `jne`: the jump carries less, equal and
// unordered, so the lower bound wins only when it is genuinely above.
//
// Both `fild` are followed by a guarded `fadd DWORD PTR ds:0x891214`, and that
// constant is 4294967296.0 -- the standard unsigned-to-float fixup. So the
// count and the index are unsigned, and so is every comparison made with them
// (`jbe`, `jae`). It matters at the index: 0x007C4B80 is the CRT's _ftol and
// answers a signed integer, and a negative one becomes an index past the end
// of any table rather than an index before its start.
//
// Where the rounding sits: the clamped input is stored to four bytes at
// 0x00673028 or 0x0067302E, and the fraction at 0x00673091. Nothing else is --
// the ratio, the position along the table and the final mix all stay on the
// register stack.
//
// The right-hand neighbour is the index plus one held back at the last sample,
// and both sample reads fall back on the type default when the index has run
// past the array. Attrib_ArrayGetCount (0x00452940, thiscall, the count is the
// halfword at +2 and the elements start at +8) and Attrib_DefaultValuePtr
// (0x006269B0, cdecl) are ours already, so both go by address with `CodeAt`.

namespace nfs::attrib {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// A float the original reads out of its own image. Spelled as an address so
// that `make consts` sees the same word on both sides.
inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline long double Wide(float value) { return value; }

// One rounding to float, forced through memory: at -O3 naming the type is not
// enough to make GCC leave the register stack.
inline float Narrow(long double wide) {
    volatile float slot = static_cast<float>(wide);
    return slot;
}



// The sample at this index, or the default for a four-byte type when the index
// has run past the array. The count is asked for again at each of the two
// reads, exactly as the original asks.
inline const float* SampleOrDefault(void* holder, unsigned index) {
    void* const record = At<void*>(holder, 0x08u);
    if (index < static_cast<const Array*>(record)->Count()) {
        return &At<float>(record, 0x08u + index * 4u);
    }
    return static_cast<const float*>(DefaultValuePtr(4));
}

}  // namespace

long double Physics_Info_Torque(void* holder, float at) {
    void* const record = At<void*>(holder, 0x08u);
    const float upper = At<float>(record, 0x58u);
    const float lower = At<float>(record, 0x5cu);
    const float right = At<float>(record, 0x54u);

    float value = at < upper ? at : upper;
    if (lower > value) {
        value = lower;
    }

    const unsigned count =
        static_cast<const Array*>(At<void*>(holder, 0x08u))->Count();
    if (count <= 1u) {
        return Constant(NFS_AT(sharedFloatZero));
    }

    const unsigned last = count - 1u;
    const long double position = ((Wide(value) - lower) / (Wide(right) - lower)) *
                                 static_cast<long double>(last);

    const unsigned index = static_cast<unsigned>(::nfs::math::IntegerConversion::ToInt32(position));
    const float fraction = Narrow(position - static_cast<long double>(index));

    const float base = *SampleOrDefault(holder, index);

    unsigned next = last;
    if (index + 1u < last) {
        next = index + 1u;
    }

    return (Wide(*SampleOrDefault(holder, next)) - base) * fraction + base;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00672fe0, nfs::attrib::Physics_Info_Torque);
NFS_DIAGNOSTIC_CODE(0x00672fe0, nfs::attrib::Physics_Info_Torque);
