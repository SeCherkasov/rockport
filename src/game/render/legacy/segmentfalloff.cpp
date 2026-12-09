#include "core/field.h"
#include "core/hook.h"
#include "game/render/scene/scene_view.h"
#include "core/opaque.h"
#include "core/original.h"

// SegmentFalloff, zEcstasy.obj.

namespace nfs::render {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

// fsqrt on what is already on the x87 stack, one instruction. sqrtl would be a
// library call that sets errno on a negative argument, which the original does
// not do, and there is no libm next to the game.
inline long double Sqrt(long double value) {
    long double result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
}

}  // namespace

// 0x004FCB60. Asks how much of the value at +0xC of the object is left once a
// segment has been measured against the plane the sub-object at +0x40 carries.
//
// Read in order: half the length of the segment; the middle of the segment
// moved to the origin at +0x40..+0x48 of the sub-object; that middle dotted
// with the direction at +0x50..+0x58. When the dot product falls below minus
// the half length the whole segment is on the far side and the answer is
// nothing. Otherwise the distance of the middle from the origin is measured,
// the half length taken off it, and the answer is the value at +0xC scaled down
// by however much of the half length is left -- or the value whole, when what
// is left is not more than the half length.
//
// Both comparisons are `test ah,0x41` after `fnstsw`, which asks about equal
// and about less at once and leaves the "no answer" of a NaN on the same side
// as equal. The two `if` below are spelled so that a NaN takes that side.
//
// Two values pass through memory as a float on the way and are therefore
// narrowed there, and only there: the half length, and the half length taken
// off the distance. Everything else stays at the width of the coprocessor.
int NFS_THISCALL SegmentFalloff_4fcb60(void* self, const float* from,
                                       const float* to) {
    void* const plane = static_cast<::nfs::render::SceneView*>(self)->camera;

    const long double dx = static_cast<long double>(from[0]) - to[0];
    const long double dy = static_cast<long double>(from[1]) - to[1];
    const long double dz = static_cast<long double>(from[2]) - to[2];
    const float half =
        static_cast<float>(Sqrt(dz * dz + dy * dy + dx * dx) * 0.5L);

    const long double mx =
        (static_cast<long double>(from[0]) + to[0]) * 0.5L - At<float>(plane, 0x40);
    const long double my =
        (static_cast<long double>(from[1]) + to[1]) * 0.5L - At<float>(plane, 0x44);
    const long double mz =
        (static_cast<long double>(from[2]) + to[2]) * 0.5L - At<float>(plane, 0x48);

    const long double along = mz * At<float>(plane, 0x58) +
                              my * At<float>(plane, 0x54) +
                              mx * At<float>(plane, 0x50);
    if (-static_cast<long double>(half) > along) { return 0; }

    const float gap = static_cast<float>(Sqrt(mz * mz + my * my + mx * mx) -
                                         static_cast<long double>(half));

    const long double whole = static_cast<::nfs::render::SceneView*>(self)->projectionScale;
    if (static_cast<long double>(gap) > static_cast<long double>(half)) {
        return static_cast<int>(whole / static_cast<long double>(gap) *
                                static_cast<long double>(half));
    }
    return static_cast<int>(whole);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x004fcb60, nfs::render::SegmentFalloff_4fcb60);
NFS_DIAGNOSTIC_CODE(0x004fcb60, nfs::render::SegmentFalloff_4fcb60);
