#include "game/math/geometry/legacy_geometry.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include <bit>
#include "core/original_data/shared/split_scalar_operands.h"

#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/world/triggers/wtrigger.h"
#include "core/original_data/shared/objects.h"

// The sixteenth slice of the band.
//
// Two of the eight are near-twins of things already written: the affine build
// here takes the two squares away as one sum, where geom15's copy takes them
// away one at a time, and the two cell walks differ only in whether their
// nodes are bytes or words. In both pairs the original keeps two copies at two
// addresses, and so do we.
//
// The cell walk carries an oddity that is left exactly as it stands: its
// opening guard tests the point against the two bounds the other way round
// from the way the loop narrows them. Read the fields the way the loop reads
// them and the guard's early answer of nought cannot be reached at all; read
// them the other way and the guard is the plain inside test while the loop
// narrows away from the point. Which of the two was meant is not something
// the code says, and it is not ours to decide, so both are transcribed as
// they stand and the stand asks the pair of them in both orientations.

namespace nfs::math {
namespace {

// 0x008226B4: 16/17 down to 2/17, in application order. Keep the
// original binary32 rounding; the shared 1/17 factor is separate.
constexpr float kDescendingRampWeights[] = {
    std::bit_cast<float>(0x3f70f0f1u),
    std::bit_cast<float>(0x3f61e1e2u),
    std::bit_cast<float>(0x3f52d2d3u),
    std::bit_cast<float>(0x3f43c3c4u),
    std::bit_cast<float>(0x3f34b4b5u),
    std::bit_cast<float>(0x3f25a5a6u),
    std::bit_cast<float>(0x3f169697u),
    std::bit_cast<float>(0x3f078788u),
    std::bit_cast<float>(0x3ef0f0f1u),
    std::bit_cast<float>(0x3ed2d2d3u),
    std::bit_cast<float>(0x3eb4b4b5u),
    std::bit_cast<float>(0x3e969697u),
    std::bit_cast<float>(0x3e70f0f1u),
    std::bit_cast<float>(0x3e34b4b5u),
    std::bit_cast<float>(0x3df0f0f1u),
};

// The width the original keeps on the coprocessor stack. A `long double` name
// over an expression built out of floats does not widen it: by type the
// operation is still narrow, and GCC is free to round it when it spills. One
// wide operand per operation is what makes the arithmetic wide, and this is
// how that operand is spelled.
inline long double Wide(float value) { return value; }

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline long double SquareRoot(long double value) {
    long double result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
}

inline long double Doubled(long double value) { return value + value; }

// The distance from a point to the place held by one list entry. Both halves
// of the function below spell this out; it is written once here because the
// two spellings are the same instruction for instruction.
//
// The place sits at +0x40 of the object, not at its head: the original loads
// [obj+0x40] and only then does `add eax,0x40`, so the two loads that follow
// read +0x44 and +0x48. Spelled from the head instead, every distance is
// gathered from whatever lies in the first twelve bytes, and the answer is
// noise. What that answer feeds is the distance to the listener, so a positional
// sound is attenuated out of hearing while unpositioned music plays on.
inline long double ReachTo(const void* object, const void* point) {
    const long double along = Wide(At<float>(object, 0x40)) - At<float>(point, 0x00);
    const long double across = Wide(At<float>(object, 0x44)) - At<float>(point, 0x04);
    const long double through = Wide(At<float>(object, 0x48)) - At<float>(point, 0x08);
    return SquareRoot((through * through + across * across) + along * along);
}

}  // namespace

// How far the given point is from the places held by the leading entries of
// two global lists, whichever of the two is nearer, and never more than a
// hundred thousand. An empty list — the head pointing at itself, or at
// nothing, or at four — contributes nothing.
//
// The two halves are not symmetric. The first keeps its distance at full
// stack width; the second stores a float copy before it compares, and hands
// that rounded copy back when it wins. The ceiling only applies to the first.
//
// The answer is wide: on every path but one the value handed back is what
// `fsqrt` left in st(0), and nothing rounds it. Declared `float`, the answer
// would go out through `fstps`/`flds` -- a number the original never made.
long double NearestLeadingEntryDistance(const void* point) {
    long double best = Constant(NFS_AT_INT(sharedFloat100000));

    const unsigned first = reinterpret_cast<unsigned>(NFS_OBJ(bss_00919650, .field_44));
    if (first != NFS_AT(bss_00919650, __builtin_offsetof(::nfs::copy::Bss_00919650, field_44)) && first != 0u && first - 4u != 0u) {
        const void* entry = reinterpret_cast<const void*>(first - 4u);
        const long double reach =
            ReachTo(At<const void*>(entry, 0x1c), point);
        best = reach < Constant(NFS_AT_INT(sharedFloat100000)) ? reach : Constant(NFS_AT_INT(sharedFloat100000));
    }

    const unsigned second = [] {
        unsigned bits;
        __builtin_memcpy(&bits, &NFS_OBJ(bss_009196C0, .field_44), sizeof(bits));
        return bits;
    }();
    if (second == NFS_AT(bss_009196C0, __builtin_offsetof(::nfs::copy::Bss_009196C0, field_44)) || second == 0u || second - 4u == 0u) {
        return best;
    }

    const void* entry = reinterpret_cast<const void*>(second - 4u);
    const long double reach = ReachTo(At<const void*>(entry, 0x1c), point);
    // `fst DWORD PTR [esp+0xc]` at 0x004BA129 keeps the wide value on the
    // stack and lays a rounded copy beside it: the comparison below is wide,
    // the answer handed back is the copy. A named float rounds only where the
    // compiler chooses to; the slot rounds where the original does.
    volatile float roundedSlot = static_cast<float>(reach);
    const float rounded = roundedSlot;
    return reach < best ? rounded : best;
}

// An object spread into four rows of four floats. The first row is its place,
// the third its heading; both are copied bit for bit rather than through the
// stack. The second row is the cross of the heading with the place when one
// flag bit is set in the object's word at sixteen, and a straight up otherwise.
// The fourth row is a second place, present only when the caller asks for it,
// and drawn back along the second row by half the object's length when the
// caller asks for that as well.
void NFS_THISCALL SpreadFrameFromObject(const void* self, void* result,
                                        unsigned char wanted,
                                        unsigned char drawnBack) {
    auto* const wTrigger = static_cast<const ::nfs::world::WTrigger*>(self);
    At<int>(result, 0x00) = At<int>(self, 0x00);
    At<int>(result, 0x04) = At<int>(self, 0x04);
    At<int>(result, 0x08) = At<int>(self, 0x08);
    At<int>(result, 0x0c) = 0;

    if (At<int>(self, 0x10) & 0x100000) {
        ::nfs::StoreWord<float>(result, 0x10,
                                At<float>(self, 0x24) * At<float>(self, 0x08) -
                                  At<float>(self, 0x28) * At<float>(self, 0x04));
        ::nfs::StoreWord<float>(result, 0x14,
                                At<float>(self, 0x28) * At<float>(self, 0x00) -
                                  At<float>(self, 0x20) * At<float>(self, 0x08));
        ::nfs::StoreWord<float>(result, 0x18,
                                At<float>(self, 0x04) * At<float>(self, 0x20) -
                                  At<float>(self, 0x24) * At<float>(self, 0x00));
    } else {
        At<int>(result, 0x10) = 0;
        At<unsigned>(result, 0x14) = 0x3f800000u;
        At<int>(result, 0x18) = 0;
    }

    At<int>(result, 0x1c) = 0;
    At<int>(result, 0x20) = At<int>(self, 0x20);
    At<int>(result, 0x24) = At<int>(self, 0x24);
    At<int>(result, 0x28) = At<int>(self, 0x28);
    At<int>(result, 0x2c) = 0;

    if (wanted == 0) {
        At<int>(result, 0x30) = 0;
        At<int>(result, 0x34) = 0;
        At<int>(result, 0x38) = 0;
        At<unsigned>(result, 0x3c) = 0x3f800000u;
        return;
    }

    At<int>(result, 0x30) = At<int>(self, 0x30);
    At<int>(result, 0x34) = wTrigger->field_34;
    At<int>(result, 0x38) = wTrigger->field_38;
    At<unsigned>(result, 0x3c) = 0x3f800000u;

    if (drawnBack == 0) { return; }

    At<float>(result, 0x30) -=
        wTrigger->field_14 * At<float>(result, 0x10) * Constant(NFS_AT_INT(sharedGeneralHalf));
    At<float>(result, 0x34) -=
        wTrigger->field_14 * At<float>(result, 0x14) * Constant(NFS_AT_INT(sharedGeneralHalf));
    At<float>(result, 0x38) -=
        At<float>(result, 0x18) * wTrigger->field_14 * Constant(NFS_AT_INT(sharedGeneralHalf));
}

// A quaternion spread into a four-by-four with sixteen-byte rows, the
// quaternion being the object. This is geom15's build with one difference: the
// diagonal takes the sum of two squares away in a single step instead of
// taking them away one after the other, which rounds differently, so the two
// stay apart.


// One value poured into sixteen consecutive slots with a falling ramp of
// weights — sixteen seventeenths into the first, one seventeenth into the
// last — added to whatever is already there. The source is emptied afterwards.
void SpreadValueDownRampBody(void* source, void* destination) {
    // Source may alias a destination slot, so reload it after each store.
    unsigned offset = 0;
    for (const float weight : kDescendingRampWeights) {
        At<float>(destination, offset) += At<float>(source, 0) * weight;
        offset += sizeof(float);
    }
    At<float>(destination, offset) += At<float>(source, 0) * Constant(NFS_AT_INT(sharedFloat0p05882353));
    At<float>(source, 0) = 0.0f;
}

// A walk down a tree of four-way cells whose nodes are single bytes: the first
// byte of a node is the child for that quarter, and a child of nought ends the
// walk with the second byte as the answer. The box halves at every step, and
// which half is kept is decided against the middle held at full stack width
// while the bound written back is the rounded copy.
//
// The two middles are not alike. The one across is compared wide -- `fcomp
// st(1)` at 0x0073D5F3 -- and only then rounded into the bound; the one down
// is laid into `[esp]` first (0x0073D5EC) and compared as the rounded copy.
//
// The opening guard is the unreachable one described at the head of the file.
int NFS_THISCALL ProbeByteCellTree(const void* self, float across, float down) {
    const void* box = At<const void*>(self, 0x08);
    float lowAcross = At<float>(box, 0x04);
    float lowDown = At<float>(box, 0x08);
    float highAcross = At<float>(box, 0x0c);
    float highDown = At<float>(box, 0x10);
    unsigned index = 0;

    if (across < lowAcross && across > highAcross && down < lowDown &&
        down > highDown) {
        return 0;
    }

    const unsigned char* nodes = At<const unsigned char*>(self, 0x18);
    if (nodes[0] != 0) {
        do {
            const long double middleAcross =
                (Wide(highAcross) + lowAcross) * Constant(NFS_AT_INT(sharedGeneralHalf));
            volatile float middleAcrossSlot =
                static_cast<float>(middleAcross);
            const float middleAcrossKept = middleAcrossSlot;
            volatile float middleDownSlot =
                (highDown + lowDown) * Constant(NFS_AT_INT(sharedGeneralHalf));
            const float middleDown = middleDownSlot;
            const bool pastAcross = !(across < middleAcross);
            const bool pastDown = !(down < middleDown);

            if (pastAcross) {
                lowAcross = middleAcrossKept;
                index = nodes[index * 4 + (pastDown ? 3 : 2)];
            } else {
                highAcross = middleAcrossKept;
                index = nodes[index * 4 + (pastDown ? 1 : 0)];
            }

            if (pastDown) {
                lowDown = middleDown;
            } else {
                highDown = middleDown;
            }
        } while (nodes[index * 4] != 0);
    }

    return nodes[index * 4 + 1];
}

// The same walk over a tree whose nodes are pairs of words instead of pairs of
// bytes, held at a different offset in the object. Written out separately
// because the original holds it separately.
int NFS_THISCALL ProbeWordCellTree(const void* self, float across, float down) {
    const void* box = At<const void*>(self, 0x08);
    float lowAcross = At<float>(box, 0x04);
    float lowDown = At<float>(box, 0x08);
    float highAcross = At<float>(box, 0x0c);
    float highDown = At<float>(box, 0x10);
    unsigned index = 0;

    if (across < lowAcross && across > highAcross && down < lowDown &&
        down > highDown) {
        return 0;
    }

    const unsigned short* nodes = At<const unsigned short*>(self, 0x1c);
    if (nodes[0] != 0) {
        do {
            const long double middleAcross =
                (Wide(highAcross) + lowAcross) * Constant(NFS_AT_INT(sharedGeneralHalf));
            volatile float middleAcrossSlot =
                static_cast<float>(middleAcross);
            const float middleAcrossKept = middleAcrossSlot;
            volatile float middleDownSlot =
                (highDown + lowDown) * Constant(NFS_AT_INT(sharedGeneralHalf));
            const float middleDown = middleDownSlot;
            const bool pastAcross = !(across < middleAcross);
            const bool pastDown = !(down < middleDown);

            if (pastAcross) {
                lowAcross = middleAcrossKept;
                index = nodes[index * 4 + (pastDown ? 3 : 2)];
            } else {
                highAcross = middleAcrossKept;
                index = nodes[index * 4 + (pastDown ? 1 : 0)];
            }

            if (pastDown) {
                lowDown = middleDown;
            } else {
                highDown = middleDown;
            }
        } while (nodes[index * 4] != 0);
    }

    return nodes[index * 4 + 1];
}

// The squared distance from a point to a span in the ground plane, the span
// being the object: its two ends at nought and at sixteen, and the reciprocal
// of its length at twenty-eight. The position along the span is found by
// projecting and is then squared through that reciprocal twice; before the
// ends it answers the distance to the near end, past them the far end.
//
// Only one of the two differences on the middle path goes through a float
// before it is squared. The other stays at full stack width.
//
// The answer is wide by all three paths: each ends on `faddp` and `ret 0x4`,
// and nothing rounds what st(0) holds. The span, and the position along it,
// go through slots of their own -- 0x007627E1, 0x007627F4, 0x00762815 -- and
// so does the one difference at 0x00762889.


// The smallest and largest of each of three components across an array of
// points with a stride of sixteen. With no points at all both answers are
// zeroed; otherwise they start at plus and minus nine million nine hundred and
// ninety-nine thousand nine hundred and ninety-nine and close in from there.


// The thunk. edx is the loop counter of 0x00823104: `inc edx` and a compare
// against 0x0090bd18 stand immediately after the call. See core/preserve.h.
NFS_KEEP_EDX_CDECL(2, SpreadValueDownRamp, (void*, void*),
                   SpreadValueDownRampBody)

}  // namespace nfs::math

NFS_BIND_CODE(0x004ba050, nfs::math::NearestLeadingEntryDistance);
NFS_DIAGNOSTIC_CODE(0x004ba050, nfs::math::NearestLeadingEntryDistance);
NFS_BIND_CODE(0x006200f0, nfs::math::SpreadFrameFromObject);
NFS_DIAGNOSTIC_CODE(0x006200f0, nfs::math::SpreadFrameFromObject);
NFS_BIND_CODE(0x008226b4, nfs::math::SpreadValueDownRamp);
NFS_DIAGNOSTIC_CODE(0x008226b4, nfs::math::SpreadValueDownRamp);
NFS_BIND_CODE(0x0073d560, nfs::math::ProbeByteCellTree);
NFS_DIAGNOSTIC_CODE(0x0073d560, nfs::math::ProbeByteCellTree);
NFS_BIND_CODE(0x0073d660, nfs::math::ProbeWordCellTree);
NFS_DIAGNOSTIC_CODE(0x0073d660, nfs::math::ProbeWordCellTree);
NFS_BIND_CODE(0x007627b0, nfs::math::SquaredDistanceToSpanXZ);
NFS_DIAGNOSTIC_CODE(0x007627b0, nfs::math::SquaredDistanceToSpanXZ);
NFS_BIND_CODE(0x00767180, nfs::math::BoundPointArray);
NFS_DIAGNOSTIC_CODE(0x00767180, nfs::math::BoundPointArray);
