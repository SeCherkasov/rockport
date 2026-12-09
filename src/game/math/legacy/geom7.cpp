#include "game/math/geometry/legacy_geometry.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/frontend/engine/frontend_presentation_storage.h"
#include "game/frontend/widescreen.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/minimap.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// The first slice of the 161-400 byte band. Three things in here are worth
// saying before the code says them.
//
// Two of the unpackers below read fixed-point components that are not byte
// aligned: one packs four twelve-bit fields into six bytes, the other four
// six-bit fields into three. Both spend their high bits on the first three
// components and glue the leftover low bits into the fourth, so the fourth
// component is assembled from nibbles of all three bytes and is not stored
// anywhere as such.
//
// The three spin functions take a copy of the source when the caller hands in
// the same buffer twice: they rewrite rows they have still to read. The copy
// is exactly nine words, which is the whole of the three-by-three part they
// touch, and it is a word copy rather than a float one — a signalling NaN in
// the source has to come out the other side unchanged.
//
// The four-vector transform keeps both of the original's loops. They compute
// the same four sums, but they add the terms up in different orders, and the
// order is visible in the last bit of the result.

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

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline float SquareRoot(float value) {
    float result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
}

inline float Absolute(float value) {
    float result;
    __asm__("fabs" : "=t"(result) : "0"(value));
    return result;
}

inline long double Cosine(long double value) {
    long double result;
    __asm__("fcos" : "=t"(result) : "0"(value));
    return result;
}

inline long double Sine(long double value) {
    long double result;
    __asm__("fsin" : "=t"(result) : "0"(value));
    return result;
}

// fistp, so the current rounding mode decides, and a cast would truncate.
inline int RoundToInt(float value) {
    int result;
    __asm__ volatile("fistpl %0" : "=m"(result) : "t"(value) : "st");
    return result;
}

// The nine words the three spin functions read, taken aside when the caller
// writes over what it is still reading.
inline const float* Unalias(const float* source, const float* destination,
                            unsigned* scratch) {
    if (source != destination) {
        return source;
    }
    const unsigned* const words = reinterpret_cast<const unsigned*>(source);
    for (int index = 0; index < 9; ++index) {
        scratch[index] = words[index];
    }
    return reinterpret_cast<const float*>(scratch);
}

// Every one of the five attached objects is reached the same way: a pointer
// out of the caller, a second pointer out of that, and the field at 0x1c.
inline float& AttachedField(void* self, unsigned slot) {
    return At<float>(At<void*>(At<void*>(self, slot), 0x2c), 0x1c);
}

}  // namespace

// Four twelve-bit fields out of six bytes, each opened from nought-to-one
// into minus-one-to-one. The first three are the high twelve bits of the
// three words; the fourth is the three low nibbles put back together in the
// order the words stand in.


// Four six-bit fields out of three bytes, each carried through its own scale
// and offset. As above, the fourth is what the other three left behind.


// A point inside the box a corner and an offset span between. The offset may
// point either way, so each pair is sorted before it is tested; a NaN
// anywhere answers no.


// The same step added to a field of the caller and to a field of each of the
// five objects it holds, with two globals set to match. The step and the
// globals both flip sign together: this is the whole of the direction the
// caller travels in.
void NFS_THISCALL ShiftAttachedRows(void* self, char reversed) {
    auto* const minimap = static_cast<::nfs::frontend::Minimap*>(self);
    // FixHUD 0x005678A0: base each resize on the original positions.
    struct Original { void* owner = nullptr; float local = 0; float child[5]{}; };
    static Original original;
    constexpr unsigned slots[5] = {0x3c, 0x40, 0x44, 0x48, 0x90};
    if (original.owner != self) {
        original.owner = self;
        original.local = minimap->field_b8;
        for (unsigned i = 0; i < 5; ++i) original.child[i] = AttachedField(self, slots[i]);
    }
    const float offset = ::nfs::frontend::widescreen::HudOffset();
    const float step = reversed ? -offset : offset;
    ::nfs::frontend::MinimapArrowOffsetX() = reversed ? -offset : 0.0f;
    Global<float>(NFS_AT(bss_0091CF0C)) = reversed ? -0.9375f : 0.9375f;
    minimap->field_b8 = original.local + step;
    for (unsigned i = 0; i < 5; ++i) AttachedField(self, slots[i]) = original.child[i] + step;

    At<int>(At<void*>(minimap->field_90, 0x2c), 0x20) = At<int>(self, 0xbc);
}

// The sum of two vectors brought to a length of one. A sum shorter than a
// hundred-thousandth squared is answered with the third axis rather than with
// a division; a NaN goes down the dividing path, which is where the original
// sends it.


// Of two records, the one whose point is nearer, copied out whole. A record
// whose flag byte is clear keeps the sentinel distance and so loses; when
// both are clear nothing is written at all and the destination is left as the
// caller had it.
void NFS_STDCALL CopyNearerRecord(const float* point, const void* first,
                                  const void* second, void* result) {
    const bool firstLive = At<char>(first, 0x51) != 0;
    const bool secondLive = At<char>(second, 0x51) != 0;
    if (!firstLive && !secondLive) {
        return;
    }

    float toFirst = Constant(NFS_AT_INT(rdata_008B5B2C));
    float toSecond = Constant(NFS_AT_INT(rdata_008B5B2C));

    if (firstLive) {
        const float dz = point[2] - At<float>(first, 0x8);
        const float dy = point[1] - At<float>(first, 0x4);
        const float dx = point[0] - At<float>(first, 0x0);
        toFirst = dx * dx + dy * dy + dz * dz;
    }
    if (secondLive) {
        const float dz = point[2] - At<float>(second, 0x8);
        const float dy = point[1] - At<float>(second, 0x4);
        const float dx = point[0] - At<float>(second, 0x0);
        toSecond = dx * dx + dy * dy + dz * dz;
    }

    const void* const nearer = toFirst < toSecond ? first : second;
    const unsigned* const source = static_cast<const unsigned*>(nearer);
    unsigned* const target = static_cast<unsigned*>(result);
    for (int index = 0; index < 22; ++index) {
        target[index] = source[index];
    }
}

// A table of integers sampled at a fractional index and rounded back to an
// integer. Below the table and above it the ends answer for themselves; in
// between the two neighbours are walked across. The index is floored through
// the sign bit of the remainder rather than through a comparison, which is
// how the original spells it and what makes a negative nought step back.
int NFS_THISCALL SampleIntegerRamp(const void* self, float position) {
    const int count = At<int>(self, 0x10);
    if (count < 1) {
        return 0;
    }

    const int* const table = At<const int*>(self, 0x20);
    if (position <= Constant(NFS_AT_INT(sharedFloatZero))) {
        return table[0];
    }
    if (static_cast<float>(count) <= position) {
        return table[count];
    }

    const int nearest = RoundToInt(position);
    const float remainder = position - static_cast<float>(nearest);
    const int index = nearest + (At<int>(&remainder, 0) >> 31);

    const int base = table[index];
    const int step = table[index + 1] - base;
    const float sampled =
        static_cast<float>(step) * (position - static_cast<float>(index)) +
        static_cast<float>(base);
    return RoundToInt(sampled);
}

// The squared distance from a point to the infinite line through two others.
// The foot of the perpendicular is not held to the segment.


// Some vector at right angles to the one given. Which of the three forms is
// used depends on which component is largest in size, so that the answer
// never comes out at nought for a vector that is not. The three forms are
// written in the order the original writes their components, which is not the
// same order in each.


// Three-by-three, spun about the first axis by a fraction of a turn. The row
// the axis lies along is carried across word for word.


// The same about the second axis. The signs are the other way round here,
// which is what the middle axis of three always does.


// And about the third.


// Sixteen fields taken through the same factor in place.


// A run of four-component points through a four-by-four, with the step
// between one point and the next given by the caller. A step of nought is
// read as sixteen bytes coming in and twelve going out, which is the two
// layouts this is used with.


// A four-by-four rewritten into another basis: the rows are taken in the
// order two, nought, one, three, and inside each row the components are
// reordered and some of them turned round. The second row picks up an extra
// pair of sign changes the others do not, which is the handedness swapping
// over.


// For each record that carries the flag, the middle of a pair of points and
// half of the span between two of its fields, the low end of that span left
// standing at the negative of the high one. The original walks four records
// at a time with a tail for the rest; the two together come to exactly the
// count, so one loop says the same thing.
void NFS_THISCALL WRoadNav_ClampCookieCentres(void* /*self*/, void* records, int count) {
    const float half = Constant(NFS_AT_INT(sharedGeneralHalf));

    for (int index = 0; index < count; ++index) {
        void* const record = static_cast<char*>(records) + index * 0x40;
        if ((At<char>(record, 0x28) & 1) == 0) {
            continue;
        }

        At<float>(record, 0x30) =
            (At<float>(record, 0x00) + At<float>(record, 0x08)) * half;
        At<float>(record, 0x38) =
            (At<float>(record, 0x04) + At<float>(record, 0x0c)) * half;

        const float span =
            (At<float>(record, 0x24) - At<float>(record, 0x20)) * half;
        At<float>(record, 0x24) = span;
        At<float>(record, 0x20) = -span;
    }
}

// A run of four-component vectors through a four-by-four. The original has
// two loops for this, one for the caller that writes over what it reads and
// one for the caller that does not, and they add the four products up in
// different orders. Both are kept: the difference is one bit wide, but it is
// a bit, and this runs on geometry that is compared against itself elsewhere.


}  // namespace nfs::math

NFS_BIND_CODE(0x00496d90, nfs::math::UnpackTwelveBitQuad);
NFS_DIAGNOSTIC_CODE(0x00496d90, nfs::math::UnpackTwelveBitQuad);
NFS_BIND_CODE(0x00496e40, nfs::math::UnpackSixBitQuad);
NFS_DIAGNOSTIC_CODE(0x00496e40, nfs::math::UnpackSixBitQuad);
NFS_BIND_CODE(0x005158b0, nfs::math::PointInsideSpannedBox);
NFS_DIAGNOSTIC_CODE(0x005158b0, nfs::math::PointInsideSpannedBox);
NFS_BIND_CODE(0x005678a0, nfs::math::ShiftAttachedRows);
NFS_DIAGNOSTIC_CODE(0x005678a0, nfs::math::ShiftAttachedRows);
NFS_BIND_CODE(0x005b6980, nfs::math::NormaliseSum);
NFS_DIAGNOSTIC_CODE(0x005b6980, nfs::math::NormaliseSum);
NFS_BIND_CODE(0x00763ff0, nfs::math::CopyNearerRecord);
NFS_DIAGNOSTIC_CODE(0x00763ff0, nfs::math::CopyNearerRecord);
NFS_BIND_CODE(0x004e1410, nfs::math::SampleIntegerRamp);
NFS_DIAGNOSTIC_CODE(0x004e1410, nfs::math::SampleIntegerRamp);
NFS_BIND_CODE(0x005c9ce0, nfs::math::SquaredDistanceToLine);
NFS_DIAGNOSTIC_CODE(0x005c9ce0, nfs::math::SquaredDistanceToLine);
NFS_BIND_CODE(0x0048db70, nfs::math::PerpendicularToLargestAxis);
NFS_DIAGNOSTIC_CODE(0x0048db70, nfs::math::PerpendicularToLargestAxis);
NFS_BIND_CODE(0x005c6570, nfs::math::SpinRowsAboutFirstAxis);
NFS_DIAGNOSTIC_CODE(0x005c6570, nfs::math::SpinRowsAboutFirstAxis);
NFS_BIND_CODE(0x005c6620, nfs::math::SpinRowsAboutSecondAxis);
NFS_DIAGNOSTIC_CODE(0x005c6620, nfs::math::SpinRowsAboutSecondAxis);
NFS_BIND_CODE(0x005c66d0, nfs::math::SpinRowsAboutThirdAxis);
NFS_DIAGNOSTIC_CODE(0x005c66d0, nfs::math::SpinRowsAboutThirdAxis);
NFS_BIND_CODE(0x006be4c0, nfs::math::ScaleSixteenFields);
NFS_DIAGNOSTIC_CODE(0x006be4c0, nfs::math::ScaleSixteenFields);
NFS_BIND_CODE(0x00493480, nfs::math::TransformPointsStrided);
NFS_DIAGNOSTIC_CODE(0x00493480, nfs::math::TransformPointsStrided);
NFS_BIND_CODE(0x0045e240, nfs::math::PermuteMatrixAxes);
NFS_DIAGNOSTIC_CODE(0x0045e240, nfs::math::PermuteMatrixAxes);
NFS_BIND_CODE(0x00765e40, nfs::math::WRoadNav_ClampCookieCentres);
NFS_DIAGNOSTIC_CODE(0x00765e40, nfs::math::WRoadNav_ClampCookieCentres);
NFS_BIND_CODE(0x004931b0, nfs::math::TransformFourVectors);
NFS_DIAGNOSTIC_CODE(0x004931b0, nfs::math::TransformFourVectors);
