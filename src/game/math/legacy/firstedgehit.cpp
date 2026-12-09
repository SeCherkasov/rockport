#if defined(__x86_64__)
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/vectors/vector_middle.h"
#include "core/field.h"
namespace nfs::math {
int ComponentsWithinTolerance2(const float* left, const float* right, float tolerance);
void NormalisePlanar(float* result, const float* source);
}  // namespace nfs::math



// An eighth slice of the 0x0065A470..0x007661D0 band; the file header of
// band65a470.cpp describes the band and the habits of the original that recur
// across it.

namespace nfs::math {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// The two-component normalise at 0x0045F3C0. It writes exactly two floats, and
// on a zero-length input it answers (1, 0) rather than dividing.
inline void Normalise(float* out, const float* in) {
    ::nfs::math::NormalisePlanar(out, in);
}

// 0x0045F6D0 -- are two two-component vectors the same to within a tolerance,
// component by component.
inline int Same(const float* left, const float* right, float tolerance) {
    return ::nfs::math::ComponentsWithinTolerance2(
        left, right, tolerance);
}

inline Calculation Wide(float value) { return value; }

// One `fstp` of the original into four bytes. Naming the type is not enough at
// -O3: an expression made of floats is a float expression and the value stays
// on the register stack at full width, so the volatile slot is what forces the
// store.
inline float Narrow(Calculation value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

// A value the original carries through the register stack rather than through a
// general register. For a number the two routes are the same; for a signalling
// not-a-number they are not, because the load quietens it.
inline float ThroughCoprocessor(float value) {
    const volatile Calculation loaded = value;
    return Narrow(loaded);
}

inline unsigned LoadWord(const void* base, unsigned offset) {
    unsigned value = 0;
    __builtin_memcpy(&value,
                     static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00723030 -- where a ray first meets the outline of a closed two-
// dimensional polygon.
//
// The polygon is the object's: a signed sixteen-bit vertex count at +0x40 and
// the vertices from +0x44, two floats each. The ray is given as an origin and
// a direction; the direction is normalised on the way in, and the answer, when
// there is one, is written into the first argument as two floats.
//
// Each edge runs from vertex i to vertex (i+1) mod count -- the original spells
// the wrap as an `idiv` by the count on every iteration rather than as a
// compare. The edge direction is normalised too, and when the dot product of
// the two normalised directions is *exactly* one the two are parallel: the
// original leaves the loop there and answers separately, by asking whether the
// direction from the vertex to the origin is the same as the edge direction to
// within 0.001. If it is, the origin itself is the answer; if it is not, there
// is no answer at all -- the remaining edges are never looked at.
//
// Otherwise the crossing is the usual one. The numerator is the cross product
// of (origin - vertex) with the edge direction, the denominator the cross
// product of the edge direction with the ray direction, and a denominator
// inside +/-0.001 is thrown away. A negative parameter is thrown away as well,
// so the ray is a half-line. The point is accepted only when it lies between
// the two vertices, which is tested as the dot product of (vertex - point) with
// (next - point) being negative.
//
// One thing about this body has to be said plainly, because it is the whole
// difference between what it looks like and what it does. Once a crossing has
// been recorded, every later crossing is **discarded**: the original computes
// four differences on the already-recorded point and on the new one, stores
// each of them over the same dead stack slot, and never reads any of them.
// Whatever the source said there -- most likely a comparison of two distances
// whose answer went unused -- what the machine does is nothing at all, and so
// this body does nothing there either. The answer is the first crossing found
// walking the edges in order, not the nearest one.
//
// The stand found this body wrong on twelve of six hundred runs, and all twelve
// were the same misreading in two shapes: the widths of the crossing's two
// components, and the kinds of move that publish them. The first component is
// carried at stack width to the store that publishes it; the second is stored
// early and every later reader takes it back off the slot. Written alike they
// agreed on ordinary data and parted where the crossing lands on a vertex --
// the between test answers exactly nought there, and a bit either way decides
// whether the edge counts.
//
// What the stand holds, each measured by putting the mistake back: narrowing
// the first component gives three mismatched runs, publishing the origin with
// two float assignments instead of one word move and one load gives one -- a
// signalling not-a-number in the origin's first component, which only the word
// move carries through -- and keeping the nearest crossing instead of the first
// gives thirty. The order of the two products in the between test it does not
// hold: both are exact at stack width for every input the stand reaches, so the
// two orders round alike. That one rests on 0x007231CF.
bool NFS_MATH_THISCALL FirstEdgeHit_723030(void* self, float* answer,
                                      const float* origin,
                                      const float* direction) {
    return ::nfs::math::WithPrecision([&]<class Real>() -> bool {
        [[maybe_unused]] auto Wide = [](float value) -> Real { return static_cast<Real>(value); };

        float ray[2];
        Normalise(ray, direction);

        const float originX = origin[0];
        const float originY = origin[1];

        const int count = At<short>(self, 0x40);
        if (count <= 0) {
            return false;
        }

        const float* vertices = &At<float>(self, 0x44);
        bool found = false;

        for (int index = 0; index < count; ++index) {
            const float vertexX = vertices[2 * index];
            const float vertexY = vertices[2 * index + 1];
            const int next = (index + 1) % count;

            const float span[2] = {vertexX - vertices[2 * next],
                                   vertexY - vertices[2 * next + 1]};
            float edge[2];
            Normalise(edge, span);

            if (Wide(edge[1]) * ray[1] + Wide(edge[0]) * ray[0] == 1.0f) {
                const float toOrigin[2] = {originX - vertexX, originY - vertexY};
                float along[2];
                Normalise(along, toOrigin);
                if (Same(along, edge, 0.001f) == 0) {
                    return false;
                }
                // Not the same kind of move. The second component goes through
                // the register stack -- `fld [eax+0x4]` at 0x007232C5 -- and the
                // first through a general register -- `mov ecx,[eax]` at
                // 0x007232C8. A load quietens a signalling not-a-number and a
                // `mov` does not, so a caller that puts one in the origin gets it
                // back in the first component and not in the second.
                answer[1] = ThroughCoprocessor(origin[1]);
                ::nfs::StoreWord(answer, 0, LoadWord(origin, 0));
                return true;
            }

            // Neither of these meets memory: 0x00723116 through 0x00723140 builds
            // both on the register stack, compares the second twice and divides
            // one by the other where they lie.
            const Real numerator = (originY - Wide(vertexY)) * edge[0] -
                                          (originX - Wide(vertexX)) * edge[1];
            const Real denominator =
                edge[1] * Wide(ray[0]) - ray[1] * Wide(edge[0]);

            if (denominator < 0.001f &&
                denominator > -0.001f) {
                continue;
            }

            const Real along = numerator / denominator;
            if (along < 0.0f) {
                continue;
            }

            // Both steps are stored -- `fstp [esp+0x48]` at 0x00723179 and
            // `fstp [esp+0x4c]` at 0x0072318E -- so both meet four bytes here. What
            // is added to them afterwards is not treated alike: the first sum stays
            // on the register stack all the way to `fstp [eax]` at 0x00723226,
            // while the second is stored at 0x007231B2 and every later reader takes
            // it back off that slot. So the crossing's first component is wide and
            // its second is not, and the test below sees them that way.
            const float stepX = Narrow(ray[0] * along);
            const float stepY = Narrow(ray[1] * along);
            const Real pointX = stepX + Wide(originX);
            const float pointY = Narrow(stepY + Wide(originY));

            const Real between =
                (vertexY - Wide(pointY)) *
                    (vertices[2 * next + 1] - Wide(pointY)) +
                (vertexX - pointX) * (vertices[2 * next] - pointX);
            if (!(between < 0.0f)) {
                continue;
            }

            // The already-found case is deliberately empty; see the note above.
            if (!found) {
                // The first component is narrowed by the store itself; the second
                // was narrowed above and goes across as a word -- `mov [eax+0x4],
                // edx` at 0x0072322D.
                answer[0] = pointX;
                found = true;
                ::nfs::StoreWord(answer, 4, LoadWord(&pointY, 0));
            }
        }

        return found;
    });
}

}  // namespace nfs::math
#else
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
int ComponentsWithinTolerance2(const float* left, const float* right, float tolerance);
void NormalisePlanar(float* result, const float* source);
}  // namespace nfs::math



// An eighth slice of the 0x0065A470..0x007661D0 band; the file header of
// band65a470.cpp describes the band and the habits of the original that recur
// across it.

namespace nfs::math {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// The two-component normalise at 0x0045F3C0. It writes exactly two floats, and
// on a zero-length input it answers (1, 0) rather than dividing.
inline void Normalise(float* out, const float* in) {
    ::nfs::Named<void(float*, const float*)>(&::nfs::math::NormalisePlanar)(out, in);
}

// 0x0045F6D0 -- are two two-component vectors the same to within a tolerance,
// component by component.
inline int Same(const float* left, const float* right, float tolerance) {
    return ::nfs::Named<int(const float*, const float*, float)>(&::nfs::math::ComponentsWithinTolerance2)(
        left, right, tolerance);
}

inline long double Wide(float value) { return value; }

// One `fstp` of the original into four bytes. Naming the type is not enough at
// -O3: an expression made of floats is a float expression and the value stays
// on the register stack at full width, so the volatile slot is what forces the
// store.
inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

// A value the original carries through the register stack rather than through a
// general register. For a number the two routes are the same; for a signalling
// not-a-number they are not, because the load quietens it.
inline float ThroughCoprocessor(float value) { return Narrow(Wide(value)); }

inline unsigned LoadWord(const void* base, unsigned offset) {
    unsigned value = 0;
    __builtin_memcpy(&value,
                     static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00723030 -- where a ray first meets the outline of a closed two-
// dimensional polygon.
//
// The polygon is the object's: a signed sixteen-bit vertex count at +0x40 and
// the vertices from +0x44, two floats each. The ray is given as an origin and
// a direction; the direction is normalised on the way in, and the answer, when
// there is one, is written into the first argument as two floats.
//
// Each edge runs from vertex i to vertex (i+1) mod count -- the original spells
// the wrap as an `idiv` by the count on every iteration rather than as a
// compare. The edge direction is normalised too, and when the dot product of
// the two normalised directions is *exactly* one the two are parallel: the
// original leaves the loop there and answers separately, by asking whether the
// direction from the vertex to the origin is the same as the edge direction to
// within 0.001. If it is, the origin itself is the answer; if it is not, there
// is no answer at all -- the remaining edges are never looked at.
//
// Otherwise the crossing is the usual one. The numerator is the cross product
// of (origin - vertex) with the edge direction, the denominator the cross
// product of the edge direction with the ray direction, and a denominator
// inside +/-0.001 is thrown away. A negative parameter is thrown away as well,
// so the ray is a half-line. The point is accepted only when it lies between
// the two vertices, which is tested as the dot product of (vertex - point) with
// (next - point) being negative.
//
// One thing about this body has to be said plainly, because it is the whole
// difference between what it looks like and what it does. Once a crossing has
// been recorded, every later crossing is **discarded**: the original computes
// four differences on the already-recorded point and on the new one, stores
// each of them over the same dead stack slot, and never reads any of them.
// Whatever the source said there -- most likely a comparison of two distances
// whose answer went unused -- what the machine does is nothing at all, and so
// this body does nothing there either. The answer is the first crossing found
// walking the edges in order, not the nearest one.
//
// The stand found this body wrong on twelve of six hundred runs, and all twelve
// were the same misreading in two shapes: the widths of the crossing's two
// components, and the kinds of move that publish them. The first component is
// carried at stack width to the store that publishes it; the second is stored
// early and every later reader takes it back off the slot. Written alike they
// agreed on ordinary data and parted where the crossing lands on a vertex --
// the between test answers exactly nought there, and a bit either way decides
// whether the edge counts.
//
// What the stand holds, each measured by putting the mistake back: narrowing
// the first component gives three mismatched runs, publishing the origin with
// two float assignments instead of one word move and one load gives one -- a
// signalling not-a-number in the origin's first component, which only the word
// move carries through -- and keeping the nearest crossing instead of the first
// gives thirty. The order of the two products in the between test it does not
// hold: both are exact at stack width for every input the stand reaches, so the
// two orders round alike. That one rests on 0x007231CF.
bool NFS_THISCALL FirstEdgeHit_723030(void* self, float* answer,
                                      const float* origin,
                                      const float* direction) {
    float ray[2];
    Normalise(ray, direction);

    const float originX = origin[0];
    const float originY = origin[1];

    const int count = At<short>(self, 0x40);
    if (count <= 0) {
        return false;
    }

    const float* vertices = &At<float>(self, 0x44);
    bool found = false;

    for (int index = 0; index < count; ++index) {
        const float vertexX = vertices[2 * index];
        const float vertexY = vertices[2 * index + 1];
        const int next = (index + 1) % count;

        const float span[2] = {vertexX - vertices[2 * next],
                               vertexY - vertices[2 * next + 1]};
        float edge[2];
        Normalise(edge, span);

        if (edge[1] * ray[1] + edge[0] * ray[0] == Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) {
            const float toOrigin[2] = {originX - vertexX, originY - vertexY};
            float along[2];
            Normalise(along, toOrigin);
            if (Same(along, edge, Constant(NFS_AT_INT(earlySharedFloat0p001))) == 0) {
                return false;
            }
            // Not the same kind of move. The second component goes through
            // the register stack -- `fld [eax+0x4]` at 0x007232C5 -- and the
            // first through a general register -- `mov ecx,[eax]` at
            // 0x007232C8. A load quietens a signalling not-a-number and a
            // `mov` does not, so a caller that puts one in the origin gets it
            // back in the first component and not in the second.
            answer[1] = ThroughCoprocessor(origin[1]);
            ::nfs::StoreWord(answer, 0, LoadWord(origin, 0));
            return true;
        }

        // Neither of these meets memory: 0x00723116 through 0x00723140 builds
        // both on the register stack, compares the second twice and divides
        // one by the other where they lie.
        const long double numerator = (originY - Wide(vertexY)) * edge[0] -
                                      (originX - Wide(vertexX)) * edge[1];
        const long double denominator =
            edge[1] * Wide(ray[0]) - ray[1] * Wide(edge[0]);

        if (denominator < Constant(NFS_AT_INT(earlySharedFloat0p001)) &&
            denominator > Constant(NFS_AT_INT(rdata_008B2A3C))) {
            continue;
        }

        const long double along = numerator / denominator;
        if (along < Constant(NFS_AT_INT(sharedFloatZero))) {
            continue;
        }

        // Both steps are stored -- `fstp [esp+0x48]` at 0x00723179 and
        // `fstp [esp+0x4c]` at 0x0072318E -- so both meet four bytes here. What
        // is added to them afterwards is not treated alike: the first sum stays
        // on the register stack all the way to `fstp [eax]` at 0x00723226,
        // while the second is stored at 0x007231B2 and every later reader takes
        // it back off that slot. So the crossing's first component is wide and
        // its second is not, and the test below sees them that way.
        const float stepX = Narrow(ray[0] * along);
        const float stepY = Narrow(ray[1] * along);
        const long double pointX = stepX + Wide(originX);
        const float pointY = Narrow(stepY + Wide(originY));

        const long double between =
            (vertexY - Wide(pointY)) *
                (vertices[2 * next + 1] - Wide(pointY)) +
            (vertexX - pointX) * (vertices[2 * next] - pointX);
        if (!(between < Constant(NFS_AT_INT(sharedFloatZero)))) {
            continue;
        }

        // The already-found case is deliberately empty; see the note above.
        if (!found) {
            // The first component is narrowed by the store itself; the second
            // was narrowed above and goes across as a word -- `mov [eax+0x4],
            // edx` at 0x0072322D.
            answer[0] = pointX;
            found = true;
            ::nfs::StoreWord(answer, 4, LoadWord(&pointY, 0));
        }
    }

    return found;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00723030, nfs::math::FirstEdgeHit_723030);
NFS_DIAGNOSTIC_CODE(0x00723030, nfs::math::FirstEdgeHit_723030);

#endif
