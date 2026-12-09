#include "game/math/geometry/legacy_geometry.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/render/lighting/xbox360_environment.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/time/published_clock_ticks.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/attrib/render/ivisualtreatment.h"
#include "core/original_data/shared/objects.h"

// The fourteenth slice of the band.
//
// The determinant here is the same expansion that geom13 has, at a second
// address, with the matrix arriving on the stack instead of in a register.
// The original carries both copies; the spill slots differ between them and
// nothing else does, so both are written out rather than one calling the
// other.
//
// The byte unpack keeps the compiler's unsigned-to-float pattern — a signed
// load and a conditional two-to-the-thirty-second — even though the values it
// runs on are masked to a byte and can never be negative.
//
// The level stamp reads the first of its three channels twice, once for each
// of two comparisons against nought that the original spells out separately.
// That is an accessor the original inlined twice; both reads are kept because
// the pointer chain in between is reloaded and could answer differently.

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

inline long double Doubled(long double value) { return value + value; }

inline long double Wide(float value) { return value; }

// The float the original leaves in a frame slot: a value stored as four bytes
// and read back. Naming the type is not enough -- at -O3 an expression of
// floats never leaves the stack in the first place, and one built out of
// `long double` is only narrowed where GCC feels like it. The volatile store
// is the rounding, and it goes wherever the original has an `fst` or `fstp`
// into its own frame.
inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

// The pattern MSVC emits for an unsigned int on the stack: load it signed and
// put the missing bit back if it came out negative.
inline long double FromUnsignedInt(int value) {
    long double result = value;
    if (value < 0) { result += Constant(NFS_AT_INT(sharedUnsigned32WrapFloat)); }
    return result;
}

// The level channels reach their value through two pointers before the field.
inline float ChannelLevel(const void* handle) {
    return *render::xbox360_environment::ReadVisualEffectFieldAtOffset(
        *At<const attrib::CollectionHandle*>(handle, 0), 0x44);
}

}  // namespace

// A vector turned by a quaternion, written out as the rotation matrix's three
// rows applied one at a time rather than as a matrix build followed by a
// multiply. The doubled third component is rounded to a float and reloaded;
// the doubled first and second are not.


// Three bytes out of a packed word, each scaled to nought-to-one, then run
// through an optional offset, an optional scale and an optional bias in that
// order. The highest of the three bytes becomes the first component. The top
// byte of the word is not read. Each of the three pointers may be null and is
// tested for it. The first component keeps its wider value across the offset
// step; the other two are read back from the floats they were stored as.


// Three channels each stamped with the tick it was last seen carrying a level
// other than nought, along with the level itself and a pair of flags. The
// third channel counts in a different tick than the first two and raises a
// different flag. A channel that reads nought is left as it stands.
void NFS_THISCALL RecordNonZeroLevels(void* self) {
    auto* const obj = static_cast<nfs::attrib::IVisualTreatment*>(self);
    void* first = obj->field_1c8;
    long double firstLevel = ChannelLevel(first);
    bool stamp = firstLevel != Constant(NFS_AT_INT(sharedFloatZero));
    if (!stamp) {
        firstLevel = ChannelLevel(first);
        stamp = firstLevel != Constant(NFS_AT_INT(sharedFloatZero));
    }
    if (stamp) {
        At<unsigned char>(first, 0x0c) = 1;
        At<unsigned char>(first, 0x0d) = 1;
        At<unsigned char>(first, 0x0e) = 0;
        At<float>(first, 0x04) =
            NFS_OBJ(publishedWorldClockTicks) * Constant(NFS_AT_INT(sharedQuarterMillisecond));
        At<float>(first, 0x08) = firstLevel;
    }

    void* second = obj->field_1c4;
    const long double secondLevel = ChannelLevel(second);
    if (secondLevel != Constant(NFS_AT_INT(sharedFloatZero))) {
        At<unsigned char>(second, 0x0c) = 1;
        At<unsigned char>(second, 0x0d) = 1;
        At<unsigned char>(second, 0x0e) = 0;
        At<float>(second, 0x04) =
            NFS_OBJ(publishedWorldClockTicks) * Constant(NFS_AT_INT(sharedQuarterMillisecond));
        At<float>(second, 0x08) = secondLevel;
    }

    void* third = obj->field_1c0;
    const long double thirdLevel = ChannelLevel(third);
    if (thirdLevel != Constant(NFS_AT_INT(sharedFloatZero))) {
        At<unsigned char>(third, 0x0d) = 1;
        At<unsigned char>(third, 0x0c) = 0;
        At<unsigned char>(third, 0x0e) = 0;
        At<float>(third, 0x04) =
            NFS_OBJ(publishedWallClockTicks) * Constant(NFS_AT_INT(sharedQuarterMillisecond));
        At<float>(third, 0x08) = thirdLevel;
    }
}

// The determinant of a four-by-four with sixteen-byte rows, expanded along
// the first row — the same expansion the register-argument copy in geom13
// carries, with the matrix taken off the stack.
//
// Wide answer, three narrow spills, five values kept on the stack: the same
// contract geom13 has, and written the same way. The spill slots are the ones
// that differ between the copies -- `fstp [esp]` at 0x005C8D7B, `fstp
// [esp+0xc]` at 0x005C8D84 and `fstp [esp+0x4]` at 0x005C8D96 -- and the
// answer is read straight off the stack top by its one caller, `fcom` at
// 0x005C8E7D.


// Where a segment meets a plane given by a point on it and a normal. The
// answer is no when the segment runs along the plane — the denominator comes
// out exactly nought — and when the crossing falls outside the segment. The
// crossing point and the parameter are both written before the parameter is
// tested, so a caller that ignores the answer still sees them.


}  // namespace nfs::math

NFS_BIND_CODE(0x005c82e0, nfs::math::UnpackBytesToVector);
NFS_DIAGNOSTIC_CODE(0x005c82e0, nfs::math::UnpackBytesToVector);
NFS_BIND_CODE(0x0073e3e0, nfs::math::RecordNonZeroLevels);
NFS_DIAGNOSTIC_CODE(0x0073e3e0, nfs::math::RecordNonZeroLevels);
NFS_BIND_CODE(0x005c8d40, nfs::math::MatrixDeterminantStacked);
NFS_DIAGNOSTIC_CODE(0x005c8d40, nfs::math::MatrixDeterminantStacked);
NFS_BIND_CODE(0x007677d0, nfs::math::IntersectSegmentWithPlane);
NFS_DIAGNOSTIC_CODE(0x007677d0, nfs::math::IntersectSegmentWithPlane);
