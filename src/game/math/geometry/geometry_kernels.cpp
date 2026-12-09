#include "game/math/geometry/geometry_kernels.h"
#include "game/math/native_transcendentals.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/geometry/native_legacy_geometry.h"
#include "game/math/vectors/vector_normalization.h"

namespace nfs::math::geometry {
namespace {
template<class Real> struct GeometryKernel {
    static Real Root(Real value) {
        volatile Real rounded = ::nfs::SquareRoot(value);
        return rounded;
    }
template<class T> static T& At(void* p, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(p) + offset);
}
template<class T> static const T& At(const void* p, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(p) + offset);
}
template<class T> static void StoreWord(void* p, unsigned offset, T value) {
    static_assert(sizeof(T) == 4);
    __builtin_memcpy(static_cast<unsigned char*>(p) + offset, &value, 4);
}
static Real Absolute(Real x) {
#if defined(__i386__)
    return __builtin_fabsl(x);
#else
    return __builtin_fabs(x);
#endif
}
static Real Wide(float x) { return x; }
static float Narrow(Real x) { volatile float f = static_cast<float>(x); return f; }
static float NarrowToFloat(Real x) { return Narrow(x); }
static float AddNarrow(float a, float b) { return Narrow(Wide(a) + b); }
static float FromBits(unsigned bits) { float f; __builtin_memcpy(&f, &bits, 4); return f; }
static unsigned BitsOf(float f) { unsigned bits; __builtin_memcpy(&bits, &f, 4); return bits; }
static const float* Point(const unsigned char* p, unsigned i) {
    return reinterpret_cast<const float*>(p + i * 16u);
}
static const float* Floats(const void* p, unsigned offset) { return &At<float>(p, offset); }
inline static constexpr unsigned IdentityWords[4] = {0, 0, 0, 0x3f800000u};
inline static constexpr float FaceNormals[18] = {1,0,0,-1,0,0,0,1,0,0,-1,0,0,0,1,0,0,-1};
static float Smaller(float a, float b) { return a < b ? a : b; }
static void Normalise3(const void* source, void* destination) {
    VectorNormalization::IntoOrZero(static_cast<const float*>(source),
                                   static_cast<float*>(destination));
}
// 0x004884A0 differs from the in-place four-vector helper: the reciprocal is
// retained in Real, and partially overlapping output is written in order.
static void Normalise4(const float* source, float* destination) {
    const Real x=source[0], y=source[1], z=source[2], w=source[3];
    const float squared = Narrow(((x*x + y*y) + z*z) + w*w);
    const Real length = Root(squared);
    const Real factor = length == 0.0f ? 0.0f : Wide(1.0f) / length;
    destination[0]=Narrow(factor*source[0]); destination[1]=Narrow(factor*source[1]);
    destination[2]=Narrow(factor*source[2]); destination[3]=Narrow(factor*source[3]);
}
static bool CrossSegmentStartFirst(const float* start, const float* point,
                           const float* end, const float* normal, float* out) {
    return CrossSegmentWithPlane(point,end,normal,out,start);
}
static bool SegmentPlaneParameter(const void* start, const void* end, const void* point,
                           const void* normal, void* crossing, void* parameter) {
    return ::nfs::math::IntersectSegmentWithPlane(start,end,point,normal,crossing,parameter);
}
static void TransformPoint(const float* source, const void* matrix, float* out) {
    const float* m=static_cast<const float*>(matrix);
    const Real x=source[0], y=source[1], z=source[2];
    out[0]=Narrow(((x*m[0]+y*m[4])+z*m[8])+m[12]);
    out[1]=Narrow(((x*m[1]+y*m[5])+z*m[9])+m[13]);
    out[2]=Narrow(((x*m[2]+y*m[6])+z*m[10])+m[14]);
}
// Original witness: AI_Math_SegmentSphereIntersect
static bool SegmentSphere(const float* from, const float* to,
                           const float* centre, float radius, float* result) {
    const float across = to[0] - Wide(from[0]);
    const float along = to[1] - Wide(from[1]);
    const float up = to[2] - Wide(from[2]);

    const float span =
        up * Wide(up) + along * Wide(along) + across * Wide(across);
    // 0x00890EC4 holds five thousandths.
    if (span < 0.005f) {
        return false;
    }

    const float twice_projection =
        static_cast<float>(((from[1] - Wide(centre[1])) * along +
                            (from[0] - Wide(centre[0])) * across +
                            (from[2] - Wide(centre[2])) * up) *
                           2.0);

    const Real spread =
        ((((centre[0] * Wide(centre[0]) + centre[1] * Wide(centre[1])) +
           from[1] * Wide(from[1])) +
          centre[2] * Wide(centre[2])) +
         from[2] * Wide(from[2])) +
        from[0] * Wide(from[0]);

    const Real inner =
        ((from[1] * Wide(centre[1]) + from[0] * Wide(centre[0])) +
         from[2] * Wide(centre[2])) *
        2.0;

    const float discriminant = static_cast<float>(
        twice_projection * Wide(twice_projection) -
        (spread - inner - radius * Wide(radius)) * span * 4.0f);

    if (discriminant < 0.0f) {
        return false;
    }

    const float along_segment = static_cast<float>(
        (-Wide(twice_projection) -
         Root(discriminant)) /
        (span + Wide(span)));

    if (along_segment < 0.0f) {
        return false;
    }
    if (along_segment > 1.0f) {
        return false;
    }

    result[0] = along_segment * Wide(across) + from[0];
    result[1] = along_segment * Wide(along) + from[1];
    result[2] = along_segment * Wide(up) + from[2];
    return true;
}

// Original witness: WWorldMath_IntersectCircle
static bool IntersectCircle(float first_x, float first_y, float second_x,
                               float second_y, float center_x, float center_y,
                               float radius, float* first, float* second) {
    const float radius2 = radius * radius;

    const Real to_first_x = static_cast<Real>(center_x) - first_x;
    const Real to_first_y = static_cast<Real>(center_y) - first_y;
    if (to_first_y * to_first_y + to_first_x * to_first_x < radius2) {
        const Real to_second_x =
            static_cast<Real>(center_x) - second_x;
        const Real to_second_y =
            static_cast<Real>(center_y) - second_y;
        if (to_second_y * to_second_y + to_second_x * to_second_x < radius2) {
            *second = 0.0f;
            *first = 0.0f;
            return true;
        }
    }

    const Real offset_x = static_cast<Real>(first_x) - center_x;
    const Real away_x = static_cast<Real>(second_x) - center_x;
    // Spilled as a float by the original and read back below, so the rounding
    // is part of the result rather than an accident of how this is written.
    const float offset_y = static_cast<float>(static_cast<Real>(first_y) -
                                              center_y);
    const Real away_y = static_cast<Real>(second_y) - center_y;

    const float step_x = static_cast<float>(away_x - offset_x);
    const Real step_y = away_y - offset_y;

    const float squared_length = static_cast<float>(
        step_y * step_y + static_cast<Real>(step_x) * step_x);
    if (squared_length == 0.0f) {
        *second = 0.0f;
        *first = 0.0f;
        return true;
    }

    const Real half_linear =
        static_cast<Real>(step_x) * offset_x +
        step_y * static_cast<Real>(offset_y);
    const float linear = static_cast<float>(half_linear + half_linear);

    const Real outside =
        ((static_cast<Real>(offset_y) * offset_y + offset_x * offset_x) -
         radius2) *
        squared_length * 4.0f;
    const Real discriminant = (half_linear + half_linear) * linear - outside;
    const float spilled = static_cast<float>(discriminant);

    // `test ah,5; jnp` leaves on C0 alone, and C0 is set for "less" and for
    // "unordered" both -- so an unordered discriminant falls through here, as
    // `< 0.0f` being false does.
    if (discriminant < 0.0f) {
        return false;
    }

    const Real root = Root(spilled);
    const Real scale =
        1.0f / (static_cast<Real>(squared_length) + squared_length);

    *first = static_cast<float>((-static_cast<Real>(linear) - root) * scale);
    const Real second_root =
        (root - linear) * scale;
    *second = static_cast<float>(second_root);

    // The first root is compared as the float it was just stored as; the second
    // stays in the register. Both tests are the flag-test spelling: `>= 0` and
    // `<= 1` are false for a NaN, which is the branch the original takes.
    const float first_root = *first;
    if (first_root >= 0.0f && first_root <= 1.0f) {
        return true;
    }
    if (!(second_root >= 0.0f)) {
        return false;
    }
    return second_root <= 1.0f;
}

// Original witness: FitSphereAndBox_5c9660
static void* FitSphereAndBox(void* sphere, unsigned count,
                             const unsigned char* points, unsigned unused,
                             float* lowest, float* highest) {
    static_cast<void>(unused);

    lowest[0] = FromBits(0x4e6e6b28u);
    lowest[1] = FromBits(0x4e6e6b28u);
    lowest[2] = FromBits(0x4e6e6b28u);
    highest[0] = FromBits(0xce6e6b28u);
    highest[1] = FromBits(0xce6e6b28u);
    highest[2] = FromBits(0xce6e6b28u);

    unsigned atLowestX = 0;
    unsigned atLowestY = 0;
    unsigned atLowestZ = 0;
    unsigned atHighestX = 0;
    unsigned atHighestY = 0;
    unsigned atHighestZ = 0;

    for (unsigned i = 0; i < count; ++i) {
        const float* point = Point(points, i);
        if (point[0] < lowest[0]) {
            lowest[0] = point[0];
            atLowestX = i;
        }
        if (point[1] < lowest[1]) {
            lowest[1] = point[1];
            atLowestY = i;
        }
        if (point[2] < lowest[2]) {
            lowest[2] = point[2];
            atLowestZ = i;
        }
        if (point[0] > highest[0]) {
            highest[0] = point[0];
            atHighestX = i;
        }
        if (point[1] > highest[1]) {
            highest[1] = point[1];
            atHighestY = i;
        }
        if (point[2] > highest[2]) {
            highest[2] = point[2];
            atHighestZ = i;
        }
    }

    const unsigned touching[6] = {atLowestX,  atLowestY,  atLowestZ,
                                  atHighestX, atHighestY, atHighestZ};

    float sumX = 0.0f;
    float sumY = 0.0f;
    float sumZ = 0.0f;
    for (unsigned slot = 0; slot < 6; ++slot) {
        const float* point = Point(points, touching[slot]);
        sumX = AddNarrow(sumX, point[0]);
        sumY = AddNarrow(sumY, point[1]);
        sumZ = AddNarrow(sumZ, point[2]);
    }

    const float sixth = (1.0f / 6.0f);
    const float middleX = NarrowToFloat(static_cast<Real>(sumX) * sixth);
    const float middleY = NarrowToFloat(static_cast<Real>(sumY) * sixth);
    const float middleZ = NarrowToFloat(static_cast<Real>(sumZ) * sixth);

    Real furthest = 0.0f;
    for (unsigned i = 0; i < count; ++i) {
        const float* point = Point(points, i);
        const Real offsetX = static_cast<Real>(point[0]) - middleX;
        const Real offsetY = static_cast<Real>(point[1]) - middleY;
        const Real offsetZ = static_cast<Real>(point[2]) - middleZ;
        const Real squared =
            (offsetZ * offsetZ + offsetY * offsetY) + offsetX * offsetX;
        const float narrowed = NarrowToFloat(squared);
        if (squared > furthest) {
            furthest = narrowed;
        }
    }

    float* centre = static_cast<float*>(sphere);
    centre[0] = middleX;
    centre[1] = middleY;
    centre[2] = middleZ;
    centre[3] = static_cast<float>(
        Root(furthest + 1.0e-5f));
    return sphere;
}

// Original witness: IntersectThreePlanesBody
static int IntersectThreePlanes(const float* third, const float* first,
                             const float* second, float* out) {
    const float p0 = first[0], p1 = first[1], p2 = first[2];
    const float q0 = second[0], q1 = second[1], q2 = second[2];
    const float r0 = third[0], r1 = third[1], r2 = third[2];

    // second x third
    const float cqrX = Narrow(Wide(r2) * q1 - Wide(r1) * q2);
    const float cqrY = Narrow(Wide(r0) * q2 - Wide(r2) * q0);
    const float cqrZ = Narrow(Wide(r1) * q0 - Wide(r0) * q1);

    // third x first
    const float crpX = Narrow(Wide(r1) * p2 - Wide(r2) * p1);
    const float crpY = Narrow(Wide(r2) * p0 - Wide(r0) * p2);
    const float crpZ = Narrow(Wide(r0) * p1 - Wide(r1) * p0);

    // first x second
    const float cpqX = Narrow(Wide(q2) * p1 - Wide(q1) * p2);
    const float cpqY = Narrow(Wide(p2) * q0 - Wide(q2) * p0);
    const float cpqZ = Narrow(Wide(q1) * p0 - Wide(p1) * q0);

    const float determinant =
        Narrow((Wide(cqrZ) * p2 + Wide(cqrY) * p1) + Wide(p0) * cqrX);

    unsigned exponent;
    __builtin_memcpy(&exponent, &determinant, sizeof exponent);
    exponent &= 0x7f800000u;
    if (exponent == 0u || exponent == 0x7f800000u) {
        return 0;
    }

    const Real reciprocal = 1.0 / determinant;

    const float p3 = first[3];
    const float aX = Narrow(Wide(cqrX) * p3);
    const float aY = Narrow(Wide(cqrY) * p3);
    const float aZ = Narrow(Wide(cqrZ) * p3);

    const float q3 = second[3];
    const float bX = Narrow(Wide(crpX) * q3);
    const float bY = Narrow(Wide(crpY) * q3);
    const float bZ = Narrow(Wide(crpZ) * q3);

    const float r3 = third[3];
    const float cX = Narrow(Wide(cpqX) * r3);
    const float cY = Narrow(Wide(cpqY) * r3);
    const float cZ = Narrow(Wide(cpqZ) * r3);

    const float sumX = Narrow((Wide(bX) + aX) + cX);
    // 6C8B0B negates before the F32 store; directed rounding sees the sign.
    const float negativeSumY = Narrow(-((Wide(bY) + aY) + cY));
    const float halfZ = Narrow(Wide(bZ) + aZ);
    const Real sumZ = Wide(halfZ) + cZ;

    out[0] = Narrow(Wide(-sumX) * reciprocal);
    out[1] = Narrow(Wide(negativeSumY) * reciprocal);
    out[2] = Narrow(-sumZ * reciprocal);
    return 1;
}

// Original witness: CrossSegmentWithPlaneBody
static bool CrossSegmentWithPlane(const float* point, const float* end,
                               const float* normal, float* out,
                               const float* start) {
    const Real acrossX = Wide(point[0]) - Wide(start[0]);
    const Real acrossY = Wide(point[1]) - Wide(start[1]);
    const Real acrossZ = Wide(point[2]) - Wide(start[2]);

    const Real alongX = Wide(end[0]) - Wide(start[0]);
    volatile float firstSlot = static_cast<float>(alongX);

    const Real alongY = Wide(end[1]) - Wide(start[1]);
    const Real alongZ = Wide(end[2]) - Wide(start[2]);

    // (z*Nz + y*Ny) + x*Nx, in the order the original folds them.
    const Real denominatorWide =
        (alongZ * Wide(normal[2]) + alongY * Wide(normal[1])) +
        alongX * Wide(normal[0]);

    volatile float denominatorSlot = static_cast<float>(denominatorWide);
    const float denominator = denominatorSlot;

    const float magnitude =
        denominatorWide < 0.0f ? -denominator : denominator;
    if (magnitude <= 1.0e-6f) {
        return false;
    }

    const Real numerator =
        (acrossZ * Wide(normal[2]) + acrossY * Wide(normal[1])) +
        acrossX * Wide(normal[0]);

    const Real quotientWide = numerator / denominator;
    volatile float quotientSlot = static_cast<float>(quotientWide);
    const float quotient = quotientSlot;

    if (!(quotientWide >= 0.0f)) {
        return false;
    }
    if (!(quotient <= 1.0f)) {
        return false;
    }

    // The direction is laid down first and read back for the scaling, exactly
    // as the original does: `out` may overlap the points it was built from.
    //
    // Both readings back have to be forced. The original stores each component
    // with `fstp` and then multiplies the memory it just wrote (`fmul
    // DWORD PTR [edx+0x4]` at 0x00487673), so the factor is the rounded value;
    // written as `out[1] = wide; ... * Wide(out[1])`, GCC stores with `fsts`
    // instead -- no pop -- and multiplies the value still on the register
    // stack, which is a whole ulp wider. The stand showed it on 392 of 3 920
    // triples, out[1] and out[2] only, out[0] never: that one travels as a
    // word and cannot be kept wide by accident.
    const float alongOne = Narrow(Wide(end[1]) - Wide(start[1]));
    const float alongTwo = Narrow(Wide(end[2]) - Wide(start[2]));

    StoreWord(out, 0x00u, BitsOf(firstSlot));
    out[1] = alongOne;
    out[2] = alongTwo;

    out[0] = static_cast<float>(Wide(quotient) * Wide(out[0]) + Wide(start[0]));
    out[1] = static_cast<float>(Wide(quotient) * Wide(alongOne) + Wide(start[1]));
    out[2] = static_cast<float>(Wide(quotient) * Wide(alongTwo) + Wide(start[2]));
    return true;
}

// Original witness: Project_6e9400
static void Project(const float* query, const float* origin, float scale,
                    const float* delta, float* nearest) {
    const Real wide =
        ((static_cast<Real>(query[2]) - origin[2]) * delta[2] +
         (static_cast<Real>(query[1]) - origin[1]) * delta[1] +
         (static_cast<Real>(query[0]) - origin[0]) * delta[0]) *
        scale;
    volatile float rounded = wide;
    Real along;
    if (!(wide < 1.0f)) {
        along = 1.0f;
    } else {
        const float kept = rounded;
        if (kept > 0.0f) {
            along = kept;
        } else {
            along = 0.0f;
        }
    }
    nearest[0] = static_cast<float>(along * delta[0] + origin[0]);
    nearest[1] = static_cast<float>(along * delta[1] + origin[1]);
    nearest[2] = static_cast<float>(along * delta[2] + origin[2]);
}

// Original witness: AISteer_Ram
static void SphereSurfaceRay(float* answer, const float* centre,
                                 float radius, const float* origin,
                                 const float* heading) {
    // The heading flattened onto XZ, and the same turned a quarter turn.
    const float flatX = heading[0];
    const float flatY = 0.0f;
    const float flatZ = heading[2];
    const float sideX = heading[2];
    const float sideY = 0.0f;
    const float sideZ = -heading[0];

    // `fstp [esp+0x30]`, `[esp+0x34]` and `[esp+0x38]` at 0x00418285,
    // 0x00418293 and 0x0041829F: all three offsets are narrowed.
    const float awayX = Narrow(Wide(origin[0]) - centre[0]);
    const float awayY = Narrow(Wide(origin[1]) - centre[1]);
    const float awayZ = Narrow(Wide(origin[2]) - centre[2]);

    const Real span = Root(
        Narrow((Wide(flatZ) * flatZ + Wide(flatY) * flatY) +
               Wide(flatX) * flatX));

    const float tiny = 1.0e-5f;

    // What every abandoned path carries forward: `mov DWORD PTR [esp+0x10],0x0`
    // at 0x004182C0. See the head of the file.
    Real along = 0.0f;

    if (span > tiny) {
        const Real over = Wide(1.0f) / span;

        const float unitX = Narrow(Wide(flatX) * over);
        const float unitY = Narrow(Wide(flatY) * over);
        // Never spilled: `fmul [esp+0x18]` at 0x0041830E leaves it on the
        // register stack, so it carries eighty bits into the sum below.
        const Real unitZ = Wide(flatZ) * over;
        const float sideNX = Narrow(Wide(sideX) * over);
        const float sideNY = Narrow(Wide(sideY) * over);
        const float sideNZ = Narrow(Wide(sideZ) * over);

        const Real toward = (Wide(awayZ) * unitZ + Wide(awayY) * unitY) +
                                   Wide(awayX) * unitX;
        const Real across = (Wide(awayZ) * sideNZ + Wide(awayY) * sideNY) +
                                   Wide(awayX) * sideNX;

        // Both go out through a slot -- and through an *argument* slot at that:
        // MSVC put `lead` where the origin pointer arrived and `mid` where the
        // heading pointer did, both values being already held in registers.
        const float lead = Narrow(span * span - Wide(radius) * radius);
        const float mid = Narrow(toward * span);
        // Stays on the register stack from its two products to the
        // discriminant: `fstp st(3)` at 0x0041838E and nothing else.
        const Real tail = across * across + toward * toward;

        float magnitude = lead;
        if (lead < 0.0f) {
            magnitude = -lead;
        }

        if (magnitude > tiny) {
            const Real spread = Wide(mid) * mid - tail * Wide(lead);
            // `fst [esp+0x48]` at 0x004183CC: a narrow copy for the root, and
            // the wide one stays for the comparison against nought.
            const float kept = Narrow(spread);
            if (spread >= 0.0) {
                const Real edge =
                    Root(kept);
                const Real scale =
                    Wide(1.0f) / lead;

                const float first = Narrow((-Wide(mid) - edge) * scale);
                // `fst [esp+0x54]` at 0x0041840E again: the narrow copy goes to
                // the minimum, the wide one is what the answer takes.
                const Real secondWide = (edge - Wide(mid)) * scale;
                const float second = Narrow(secondWide);

                if (!(first >= 0.0f)) {
                    if (secondWide >= 0.0) {
                        along = secondWide;
                    }
                } else if (!(secondWide >= 0.0)) {
                    along = first;
                } else {
                    along = Smaller(first, second);
                }
            }
        } else {
            float turn = mid;
            if (mid < 0.0f) {
                turn = -mid;
            }
            if (turn > tiny) {
                const Real root = -(tail / (Wide(mid) + Wide(mid)));
                if (root > 0.0f) {
                    along = root;
                }
            }
        }
    }

    // The raw heading, not the flattened one. The third component is never
    // spilled -- `fmul [esi+0x8]; fadd [edi+0x8]` at 0x004184AE leaves it on
    // the register stack -- so its offset below is taken eighty bits wide.
    const float hitX = Narrow(along * heading[0] + origin[0]);
    const float hitY = Narrow(along * heading[1] + origin[1]);
    const Real hitZ = along * heading[2] + origin[2];

    const float offZ = Narrow(hitZ - centre[2]);
    const float offX = Narrow(Wide(hitX) - centre[0]);
    const float offY = Narrow(Wide(hitY) - centre[1]);

    const Real reach = Root(
        Narrow((Wide(offZ) * offZ + Wide(offY) * offY) + Wide(offX) * offX));

    if (reach > tiny) {
        const Real scale = Wide(radius) / reach;
        answer[0] = Wide(offX) * scale;
        answer[1] = Wide(offY) * scale;
        answer[2] = Wide(offZ) * scale;
    } else {
        answer[0] = 0.0f;
        answer[1] = 0.0f;
        answer[2] = 0.0f;
    }
}

// Original witness: SphereAgainstOrientedBox_6ec5c0
static bool SphereAgainstOrientedBox(void* sphere, void* box, void* contact) {
    const float delta[3] = {At<float>(sphere, 0x00u) - At<float>(box, 0x00u),
                            At<float>(sphere, 0x04u) - At<float>(box, 0x04u),
                            At<float>(sphere, 0x08u) - At<float>(box, 0x08u)};
    const float radius = At<float>(sphere, 0xa0u);

    // The four-word seed at 0x008A2FD0 reads {0, 0, 0, 1.0}. It goes in word
    // by word, because the words below are read back as floats and a plain
    // store of one type read as the other is what `make types` is for.
    StoreWord(contact, 0x70u, IdentityWords[0]);
    StoreWord(contact, 0x74u, IdentityWords[1]);
    StoreWord(contact, 0x78u, IdentityWords[2]);
    StoreWord(contact, 0x7cu, IdentityWords[3]);

    float signedProjection[3];
    float absProjection[3];
    float penetration[3];
    for (unsigned axis = 0u; axis < 3u; ++axis) {
        const float* const row = &At<float>(box, 0x10u + axis * 0x10u);
        const Real raw =
            (static_cast<Real>(delta[1]) * row[1] +
             static_cast<Real>(delta[0]) * row[0]) +
            static_cast<Real>(delta[2]) * row[2];
        signedProjection[axis] = static_cast<float>(raw);
        Real magnitude = raw;
        if (raw < 0.0) {
            magnitude = -raw;
        }
        absProjection[axis] = static_cast<float>(magnitude);
        const Real limit =
            static_cast<Real>(At<float>(box, 0xa0u + axis * 4u)) + radius;
        if (magnitude >= limit) {
            return false;
        }
        penetration[axis] = static_cast<float>(magnitude - limit);
    }

    float* const point = &At<float>(contact, 0x70u);
    float* const normal = &At<float>(contact, 0x80u);

    if (absProjection[0] < At<float>(box, 0xa0u) &&
        absProjection[1] < At<float>(box, 0xa4u) &&
        absProjection[2] < At<float>(box, 0xa8u)) {
        unsigned best = 0u;
        if (penetration[1] > penetration[0]) {
            best = 1u;
        }
        if (penetration[2] > penetration[best]) {
            best = 2u;
        }
        const Real sign = signedProjection[best] > 0.0f ? -1.0 : 1.0;
        const float* const row = &At<float>(box, (best + 1u) * 0x10u);

        At<float>(contact, 0x90u) = penetration[best];
        normal[0] = static_cast<float>(sign * row[0]);
        normal[1] = static_cast<float>(sign * row[1]);
        normal[2] = static_cast<float>(sign * row[2]);

        const Real push =
            sign * (static_cast<Real>(radius) + penetration[best]);
        point[0] = static_cast<float>(push * row[0] + At<float>(sphere, 0x00u));
        point[1] = static_cast<float>(push * row[1] + At<float>(sphere, 0x04u));
        point[2] = static_cast<float>(push * row[2] + At<float>(sphere, 0x08u));
    } else {
        for (unsigned axis = 0u; axis < 3u; ++axis) {
            if (!(absProjection[axis] >= At<float>(box, 0xa0u + axis * 4u))) {
                continue;
            }
            const Real sign =
                signedProjection[axis] > 0.0f ? -1.0 : 1.0;
            const Real amount =
                sign * (static_cast<Real>(penetration[axis]) + radius);
            const float* const row = &At<float>(box, 0x10u + axis * 0x10u);
            point[0] = static_cast<float>(amount * row[0] + point[0]);
            point[1] = static_cast<float>(amount * row[1] + point[1]);
            point[2] = static_cast<float>(amount * row[2] + point[2]);
        }

        const float squared = static_cast<float>(
            (static_cast<Real>(point[0]) * point[0] +
             static_cast<Real>(point[1]) * point[1]) +
            static_cast<Real>(point[2]) * point[2]);
        const Real exact = Root(squared);
        const float length = static_cast<float>(exact);
        if (exact > radius) {
            return false;
        }
        if (length == 0.0f) {
            return false;
        }

        At<float>(contact, 0x90u) = static_cast<float>(length - radius);
        Normalise4(point, normal);

        point[0] = static_cast<float>(At<float>(sphere, 0x00u) + point[0]);
        point[1] = static_cast<float>(point[1] + At<float>(sphere, 0x04u));
        point[2] = static_cast<float>(point[2] + At<float>(sphere, 0x08u));
    }

    if (contact != sphere) {
        normal[0] = static_cast<float>(normal[0] * -1.0);
        normal[1] = static_cast<float>(normal[1] * -1.0);
        normal[2] = static_cast<float>(normal[2] * -1.0);
    }
    return true;
}

// Original witness: CollideSphereBox_48b5d0
static bool CollideSphereBox(void* sphere, const void* box, void* contact) {
    const float* const centre = static_cast<const float*>(sphere);
    const float* const place = static_cast<const float*>(box);
    float* const point = &At<float>(contact, 0x70);
    float* const normal = &At<float>(contact, 0x80);

    const float radius = At<float>(sphere, 0x90);

    float v[3];
    v[0] = Narrow(Wide(At<float>(sphere, 0xa0)) - At<float>(box, 0xa0));
    v[1] = Narrow(Wide(At<float>(sphere, 0xa4)) - At<float>(box, 0xa4));
    v[2] = Narrow(Wide(At<float>(sphere, 0xa8)) - At<float>(box, 0xa8));

    float d[3];
    d[0] = Narrow(Wide(centre[0]) - place[0]);
    d[1] = Narrow(Wide(centre[1]) - place[1]);
    d[2] = Narrow(Wide(centre[2]) - place[2]);

    for (unsigned k = 0; k < 4; ++k) {
        StoreWord(contact, 0x70 + 4 * k, IdentityWords[k]);
    }

    float w[3];
    w[0] = Narrow(Wide(d[0]) - v[0]);

    for (unsigned k = 0; k < 4; ++k) {
        StoreWord(contact, 0x80 + 4 * k, IdentityWords[k]);
    }

    w[1] = Narrow(Wide(d[1]) - v[1]);
    w[2] = Narrow(Wide(d[2]) - v[2]);

    const float* const extent = &At<float>(box, 0x90);
    const float four = 4.0f;

    float face[3];
    face[0] = Narrow(Wide(extent[2]) * extent[1] * four);
    face[1] = Narrow(Wide(extent[2]) * extent[0] * four);
    const Real last = Wide(extent[0]) * extent[1] * four;
    face[2] = Narrow(last);
    float volume = Narrow(last * face[1] * face[0]);

    float sign[3];
    float lane[3];   // the signed projection of d, then the crossed flags
    float past[3];   // the signed projection of w
    float now[3];    // A
    float before[3]; // B
    int inside = 0;

    for (int i = 0; i < 3; ++i) {
        const float* const axis = &At<float>(box, 0x10 + 16 * i);
        const Real half = extent[i];

        const Real was =
            (Wide(w[2]) * axis[2] + Wide(w[1]) * axis[1]) +
            Wide(w[0]) * axis[0];
        // test ah,0x41 / jne: zero, below or unordered take -1.
        const Real side = was > 0.0f
                                     ? Wide(1.0f)
                                     : Wide(-1.0f);
        sign[i] = Narrow(side);

        const Real is =
            ((Wide(d[2]) * axis[2] + Wide(d[1]) * axis[1]) +
             Wide(d[0]) * axis[0]) *
            side;
        const float gap = Narrow(is);
        lane[i] = Narrow(is);
        const Real then = was * side;
        past[i] = Narrow(then);

        // test ah,0x41 / jne: out unless extent + radius is strictly above.
        if (!(half + radius > gap)) {
            return false;
        }
        // test ah,0x41 / jp skips the count when above or unordered.
        if (gap <= half) {
            ++inside;
        }
        now[i] = Narrow(half - (Wide(gap) - radius));
        before[i] = Narrow(half - (then - radius));
    }

    float acc[4];
    for (unsigned k = 0; k < 4; ++k) {
        const unsigned word = 0u;
        __builtin_memcpy(&acc[k], &word, sizeof word);
    }
    lane[0] = 0.0f;
    lane[1] = 0.0f;
    lane[2] = 0.0f;

    int crossed = 0;
    if (inside < 3) {
        for (int i = 0; i < 3; ++i) {
            // test ah,0x41 / jne: crossed only when strictly beyond.
            if (past[i] > extent[i]) {
                ++crossed;
                lane[i] = 1.0f;
                const float* const axis = &At<float>(box, 0x10 + 16 * i);
                const Real push = (Wide(now[i]) - radius) * sign[i];
                acc[0] = Narrow(push * axis[0] + acc[0]);
                acc[1] = Narrow(push * axis[1] + acc[1]);
                acc[2] = Narrow(push * axis[2] + acc[2]);
            }
        }
    }

    if (crossed == 0) {
        // 0x0048BE2B: all three inside, or none crossed.
        int best = -1;
        if (face[0] > 0.0f) {
            best = 0;
            if (!(before[1] < before[0])) {
                goto third;
            }
        }
        if (face[1] > 0.0f) {
            best = 1;
            goto third;
        }
        if (best == -1) {
            goto last_face;
        }
    third:
        if (!(before[2] < before[best])) {
            goto chosen;
        }
    last_face:
        if (face[2] > 0.0f) {
            best = 2;
            goto push_out;
        }
    chosen:
        if (best == -1) {
            return false;
        }
    push_out:
        {
            const float* const axis = &At<float>(box, 0x10 + 16 * best);
            const Real side = sign[best];
            normal[0] = Narrow(side * axis[0]);
            normal[1] = Narrow(side * axis[1]);
            normal[2] = Narrow(side * axis[2]);
            const Real reach = -Wide(now[best]);
            At<float>(contact, 0xac) = Narrow(reach);
            const Real out = -reach;
            point[0] = Narrow(out * normal[0] + centre[0]);
            point[1] = Narrow(out * normal[1] + centre[1]);
            point[2] = Narrow(out * normal[2] + centre[2]);
        }
        goto finish;
    }

    point[0] = Narrow(Wide(acc[0]) + centre[0]);
    point[1] = Narrow(Wide(acc[1]) + centre[1]);
    point[2] = Narrow(Wide(acc[2]) + centre[2]);

    {
        float from[3];  // Q: the centre one step back
        from[0] = Narrow(Wide(centre[0]) - v[0]);
        from[1] = Narrow(Wide(centre[1]) - v[1]);
        from[2] = Narrow(Wide(centre[2]) - v[2]);
        float step[3];  // D
        step[0] = Narrow(Wide(centre[0]) - from[0]);
        step[1] = Narrow(Wide(centre[1]) - from[1]);
        step[2] = Narrow(Wide(centre[2]) - from[2]);

        const Real e0 = Wide(point[0]) - from[0];
        const Real e1 = Wide(point[1]) - from[1];
        const Real e2 = Wide(point[2]) - from[2];
        const float length2 =
            Narrow((Wide(step[0]) * step[0] + Wide(step[2]) * step[2]) +
                   Wide(step[1]) * step[1]);
        const float along =
            Narrow((e0 * step[0] + e2 * step[2]) + e1 * step[1]);

        const float epsilon = 1.0e-6f;
        // 0x41/jne, 0x5/jp, 0x41/jne: length2 > eps, along < length2,
        // along > 0, each ordered.
        if (length2 > epsilon && along < length2 &&
            along > 0.0f) {
            const Real t = Wide(along) / length2;
            float nearest[3];
            nearest[0] = Narrow(step[0] * t + from[0]);
            nearest[1] = Narrow(step[1] * t + from[1]);
            nearest[2] = Narrow(step[2] * t + from[2]);

            const Real f2 = Wide(nearest[2]) - point[2];
            const Real f1 = Wide(nearest[1]) - point[1];
            const Real f0 = Wide(nearest[0]) - point[0];
            const float distance2 = Narrow((f0 * f0 + f1 * f1) + f2 * f2);

            const Real spare = Wide(radius) * radius - distance2;
            const float spare_slot = Narrow(spare);
            // test ah,0x5 / jnp: out when below, ordered, at full width.
            if (spare < epsilon) {
                return false;
            }

            // test ah,0x41 / jp: above zero or unordered takes the edge.
            if (!(volume <= 0.0f)) {
                volume = Narrow(Root(spare_slot));
                const Real inverse =
                    1.0f /
                    Root(length2);
                const Real n0 = step[0] * inverse;
                const float n1 = Narrow(step[1] * inverse);
                const float n2 = Narrow(step[2] * inverse);
                const float back = Narrow(-Wide(volume));
                const Real m0 = n0 * back + nearest[0];
                const Real m1 = Wide(n1) * back + nearest[1];
                const float m2 = Narrow(Wide(n2) * back + nearest[2]);
                normal[0] = Narrow(m0 - point[0]);
                normal[1] = Narrow(m1 - point[1]);
                normal[2] = Narrow(Wide(m2) - point[2]);
                Normalise3(normal, normal);
                At<float>(contact, 0xac) = Narrow(
                    Root(distance2) - radius);
                goto check;
            }

            int i = 0;
            for (; i < 3; ++i) {
                // test ah,0x41 / je: taken when strictly above zero.
                if (Wide(lane[i]) * face[i] > 0.0f) {
                    const float* const axis = &At<float>(box, 0x10 + 16 * i);
                    const Real side = sign[i];
                    normal[0] = Narrow(side * axis[0]);
                    normal[1] = Narrow(side * axis[1]);
                    normal[2] = Narrow(side * axis[2]);
                    At<float>(contact, 0xac) = Narrow(-Wide(now[i]));
                    break;
                }
            }
            if (i == 3) {
                return false;
            }
            goto check;
        }

        // 0x0048BBE9. test ah,0x41 / jp: above zero or unordered.
        if (!(volume <= 0.0f)) {
            Normalise3(acc, step);
            const Real length = Root(
                Narrow((Wide(acc[0]) * acc[0] + Wide(acc[2]) * acc[2]) +
                       Wide(acc[1]) * acc[1]));
            const Real closing =
                ((Wide(step[0]) * v[0] + Wide(step[1]) * v[1]) +
                 Wide(step[2]) * v[2]) +
                radius;
            // test ah,0x41 / je: out when strictly above, ordered.
            if (length > closing) {
                return false;
            }
            // test ah,0x41 / jnp: out when below or equal, ordered.
            if (length <= epsilon) {
                return false;
            }
            const Real depth =
                ((Wide(step[0]) * acc[0] + Wide(step[2]) * acc[2]) +
                 Wide(step[1]) * acc[1]) -
                radius;
            At<float>(contact, 0xac) = Narrow(depth);
            // test ah,0x1 / je: out at zero or above, ordered, full width.
            if (depth >= 0.0f) {
                return false;
            }
            point[0] = Narrow(Wide(acc[0]) + centre[0]);
            point[1] = Narrow(Wide(acc[1]) + centre[1]);
            point[2] = Narrow(Wide(acc[2]) + centre[2]);
            normal[0] = Narrow(Wide(step[0]) * -1.0f);
            normal[1] = Narrow(Wide(step[1]) * -1.0f);
            normal[2] = Narrow(Wide(step[2]) * -1.0f);
            goto check;
        }

        // test ah,0x41 / jnp: out when radius^2 is below or equal, ordered.
        // The fourth word of the push-out takes part in the length.
        const Real length2_out =
            ((Wide(acc[0]) * acc[0] + Wide(acc[3]) * acc[3]) +
             Wide(acc[2]) * acc[2]) +
            Wide(acc[1]) * acc[1];
        if (Wide(radius) * radius <= length2_out) {
            return false;
        }

        int i = 0;
        for (; i < 3; ++i) {
            if (Wide(lane[i]) * face[i] > 0.0f) {
                const float* const axis = &At<float>(box, 0x10 + 16 * i);
                const Real side = sign[i];
                normal[0] = Narrow(side * axis[0]);
                normal[1] = Narrow(side * axis[1]);
                normal[2] = Narrow(side * axis[2]);
                break;
            }
        }
        if (i == 3) {
            return false;
        }

        point[0] = Narrow(Wide(acc[0]) + centre[0]);
        point[1] = Narrow(Wide(acc[1]) + centre[1]);
        point[2] = Narrow(Wide(acc[2]) + centre[2]);

        float direction[3];
        direction[0] = Narrow(Wide(normal[0]) * -1.0f);
        direction[1] = Narrow(Wide(normal[1]) * -1.0f);
        direction[2] = Narrow(Wide(normal[2]) * -1.0f);
        const Real exit = SphereExit(
            centre, point, direction, radius);
        // test ah,0x41 / jnp: out when below or equal, ordered.
        if (exit <= epsilon) {
            return false;
        }
        At<float>(contact, 0xac) = Narrow(-exit);
    }

check:
    // test ah,0x1 / jne: on when below zero or unordered.
    if (!(At<float>(contact, 0xac) >= 0.0f)) {
        goto finish;
    }
    return false;

finish:
    if (contact == sphere) {
        At<unsigned short>(contact, 0x9e) = 0;
        return true;
    }
    normal[0] = Narrow(Wide(normal[0]) * -1.0f);
    normal[1] = Narrow(Wide(normal[1]) * -1.0f);
    normal[2] = Narrow(Wide(normal[2]) * -1.0f);
    At<unsigned short>(contact, 0x9e) = 1;
    return true;
}

// Original witness: CollideBoxBox_4879b0
static bool CollideBoxBox(void* first, void* second, void* contact) {
    static const int kOrder[3] = {0, 2, 1};
    static const int kOthers[3][2] = {{1, 2}, {0, 2}, {0, 1}};

    float best = -100000.0f;  // 0xC7C35000 at 0x004879D0
    int bestAxis = -1;
    const void* bestBox = nullptr;
    float bestNormal[3] = {};

    for (int pass = 0; pass < 2; ++pass) {
        const void* const boxA = pass == 1 ? second : first;
        const void* const boxB = pass == 1 ? first : second;
        const float* const a = Floats(boxA, 0);
        const float* const b = Floats(boxB, 0);

        // 0x00487A19: velocity and centre differences; vx, vy, vz, dx, dy stay
        // on the register stack, dz goes through [esp+0x98].
        const Real vx = Wide(At<float>(boxA, 0xa0)) -
                               At<float>(boxB, 0xa0);
        const Real vy = Wide(At<float>(boxA, 0xa4)) -
                               At<float>(boxB, 0xa4);
        const Real vz = Wide(At<float>(boxA, 0xa8)) -
                               At<float>(boxB, 0xa8);
        const Real dx = Wide(a[0]) - b[0];
        const Real dy = Wide(a[1]) - b[1];
        const float dz = Narrow(Wide(a[2]) - b[2]);
        const float w0 = Narrow(dx - vx);
        const float w1 = Narrow(dy - vy);
        const float w2 = Narrow(Wide(dz) - vz);

        for (int i = 0; i < 3; ++i) {
            const int k = kOrder[i];
            float n[3];
            __builtin_memcpy(n, Floats(boxA, 0x10 + 0x10 * k), sizeof n);

            // 0x00487ADC: test ah,0x5 + jp -- skip when !(s < 0).
            const Real s =
                (Wide(w2) * n[2] + Wide(w1) * n[1]) + Wide(w0) * n[0];
            if (s < 0.0) {
                n[0] = Narrow(-Wide(n[0]));
                n[1] = Narrow(-Wide(n[1]));
                n[2] = Narrow(-Wide(n[2]));
            }

            float p[4];
            __builtin_memcpy(p, b, sizeof p);

            const Real t =
                ((Wide(dz) * n[2] + dy * n[1]) + dx * n[0]) -
                At<float>(boxA, 0x90 + 4 * k);

            // 0x00487B2C: the first scaled axis; the rounded projection
            // decides the side (0x00487B56, 0x00487B85).
            const float* e = Floats(boxB, 0x40);
            const Real e0 =
                (Wide(n[0]) * e[0] + Wide(n[1]) * e[1]) + Wide(n[2]) * e[2];
            volatile float e0Slot = static_cast<float>(e0);
            float acc = Narrow(t - Absolute(e0));
            const float e0Rounded = e0Slot;
            if (e0Rounded < 0.0f) {  // 0x5 + jp
                p[0] = Narrow(Wide(p[0]) - e[0]);
                p[1] = Narrow(Wide(p[1]) - e[1]);
                p[2] = Narrow(Wide(p[2]) - e[2]);
            } else if (e0Rounded > 0.0f) {  // 0x41 + jne
                p[0] = Narrow(Wide(p[0]) + e[0]);
                p[1] = Narrow(Wide(p[1]) + e[1]);
                p[2] = Narrow(Wide(p[2]) + e[2]);
            }

            // 0x00487BB2, 0x00487C33: the other two scaled axes; the wide
            // projection decides the side.
            for (unsigned row = 0x50; row <= 0x60; row += 0x10) {
                e = Floats(boxB, row);
                const Real ej = (Wide(n[0]) * e[0] +
                                        Wide(n[1]) * e[1]) +
                                       Wide(n[2]) * e[2];
                acc = Narrow(Wide(acc) - Absolute(ej));
                if (ej < 0.0) {  // 0x5 + jp
                    p[0] = Narrow(Wide(p[0]) - e[0]);
                    p[1] = Narrow(Wide(p[1]) - e[1]);
                    p[2] = Narrow(Wide(p[2]) - e[2]);
                } else if (ej > 0.0) {  // 0x41 + jne
                    p[0] = Narrow(Wide(p[0]) + e[0]);
                    p[1] = Narrow(Wide(p[1]) + e[1]);
                    p[2] = Narrow(Wide(p[2]) + e[2]);
                }
            }

            // 0x00487CB8: test ah,0x41 + je -- a gap answers 0.
            if (acc > 0.0f) {
                return false;
            }

            // 0x00487CC9: test ah,0x41 + jne -- record when q > best.
            const Real r = (vz * n[2] + vx * n[0]) + vy * n[1];
            const Real q = Wide(acc) - r;
            if (q > best) {
                best = Narrow(q);
                StoreWord(contact, 0xac, acc);
                StoreWord(contact, 0x70, BitsOf(p[0]));
                StoreWord(contact, 0x74, BitsOf(p[1]));
                StoreWord(contact, 0x78, BitsOf(p[2]));
                StoreWord(contact, 0x7c, BitsOf(p[3]));
                bestNormal[0] = n[0];
                bestNormal[1] = n[1];
                bestNormal[2] = n[2];
                bestBox = boxA;
                bestAxis = k;
                if (contact != boxA) {
                    At<unsigned short>(contact, 0x9e) = 1;
                    At<float>(contact, 0x80) = Narrow(-Wide(n[0]));
                    At<float>(contact, 0x84) = Narrow(-Wide(n[1]));
                    At<float>(contact, 0x88) = Narrow(-Wide(n[2]));
                } else {
                    StoreWord(contact, 0x80, BitsOf(n[0]));
                    StoreWord(contact, 0x84, BitsOf(n[1]));
                    StoreWord(contact, 0x88, BitsOf(n[2]));
                    At<unsigned short>(contact, 0x9e) = 0;
                }
            }
        }
    }

    if (bestBox == nullptr || bestAxis < 0) {
        return false;
    }

    const void* const other = bestBox == first ? second : first;
    const float* const centre = Floats(bestBox, 0);
    const float* const otherCentre = Floats(other, 0);
    const float* const point = Floats(contact, 0x70);

    // 0x00487E5A..0x00487EEA.
    float drift[3];
    drift[0] = Narrow(Wide(At<float>(bestBox, 0xa0)) - At<float>(other, 0xa0));
    drift[1] = Narrow(Wide(At<float>(bestBox, 0xa4)) - At<float>(other, 0xa4));
    drift[2] = Narrow(Wide(At<float>(bestBox, 0xa8)) - At<float>(other, 0xa8));
    float c[3];
    c[0] = Narrow(Wide(point[0]) - centre[0]);
    c[1] = Narrow(Wide(point[1]) - centre[1]);
    c[2] = Narrow(Wide(point[2]) - centre[2]);
    float ahead[3];
    ahead[0] = Narrow(Wide(c[0]) + drift[0]);
    ahead[1] = Narrow(Wide(c[1]) + drift[1]);
    ahead[2] = Narrow(Wide(c[2]) + drift[2]);

    const float* const extent = Floats(bestBox, 0x90);
    int inside = 0;

    for (int j = 0; j < 2; ++j) {
        const int m = kOthers[bestAxis][j];
        float u[3];
        __builtin_memcpy(u, Floats(bestBox, 0x10 + 0x10 * m), sizeof u);

        // 0x00487F3F: test ah,0x5 + jp -- skip when !(s < 0).
        const Real s =
            (Wide(u[2]) * ahead[2] + Wide(u[1]) * ahead[1]) +
            Wide(ahead[0]) * u[0];
        if (s < 0.0) {
            u[0] = Narrow(Wide(u[0]) * -1.0f);
            u[1] = Narrow(Wide(u[1]) * -1.0f);
            u[2] = Narrow(Wide(u[2]) * -1.0f);
        }

        // 0x00487F99: test ah,0x41 + jp -- clip when !(proj <= extent).
        const float reach = extent[m];
        const Real proj =
            (Wide(u[2]) * c[2] + Wide(u[1]) * c[1]) + Wide(c[0]) * u[0];
        if (proj <= reach) {
            ++inside;
            continue;
        }

        // 0x00487FB2: the face point and the corner relative to the other.
        float face[3];
        face[0] = Narrow(Wide(u[0]) * reach + centre[0]);
        face[1] = Narrow(Wide(u[1]) * reach + centre[1]);
        face[2] = Narrow(Wide(u[2]) * reach + centre[2]);
        float rel[3];
        rel[0] = Narrow(Wide(point[0]) - otherCentre[0]);
        rel[1] = Narrow(Wide(point[1]) - otherCentre[1]);
        rel[2] = Narrow(Wide(point[2]) - otherCentre[2]);

        for (int k = 0; k < 3; ++k) {
            const float* const axis = Floats(other, 0x10 + 0x10 * k);

            // 0x00488020: the corner mirrored through the other box's plane.
            const Real dot =
                (Wide(rel[2]) * axis[2] + Wide(rel[1]) * axis[1]) +
                Wide(rel[0]) * axis[0];
            const Real h = -(dot + dot);
            float start[3];
            start[0] = Narrow(h * axis[0] + point[0]);
            start[1] = Narrow(h * axis[1] + point[1]);
            start[2] = Narrow(h * axis[2] + point[2]);

            float cross[3];
            if (!CrossSegmentStartFirst(start, face, point, u,
                                                  cross)) {
                continue;
            }

            // 0x00488095.
            float z[3];
            z[0] = Narrow(Wide(cross[0]) - centre[0]);
            z[1] = Narrow(Wide(cross[1]) - centre[1]);
            z[2] = Narrow(Wide(cross[2]) - centre[2]);
            const Real f =
                -((Wide(bestNormal[2]) * z[2] + Wide(bestNormal[1]) * z[1]) +
                  Wide(z[0]) * bestNormal[0]);
            volatile float fSlot = static_cast<float>(f);
            const Real depth = f - extent[bestAxis];

            // 0x004880EC: test ah,0x5 + jp -- next plane when !(depth < 0).
            if (!(depth < 0.0)) {
                continue;
            }

            float zAhead[3];
            zAhead[0] = Narrow(Wide(z[0]) + drift[0]);
            zAhead[1] = Narrow(Wide(z[1]) + drift[1]);
            zAhead[2] = Narrow(Wide(z[2]) + drift[2]);

            int t = 0;
            for (; t < 2; ++t) {
                const int n = kOthers[m][t];
                if (n == bestAxis) {
                    // 0x00488143: test ah,0x41 + je -- out when f > extent.
                    const float fRounded = fSlot;
                    if (fRounded > extent[n]) {
                        break;
                    }
                } else {
                    const float* const row = Floats(bestBox, 0x10 + 0x10 * n);
                    Real along = (Wide(z[1]) * row[1] +
                                         Wide(z[2]) * row[2]) +
                                        Wide(z[0]) * row[0];
                    const Real side = (Wide(zAhead[1]) * row[1] +
                                              Wide(zAhead[2]) * row[2]) +
                                             Wide(zAhead[0]) * row[0];
                    // 0x0048818E: test ah,0x5 + jp.
                    if (side < 0.0) {
                        along = along * -1.0f;
                    }
                    // 0x004881A1: test ah,0x41 + je -- out when along > ext.
                    if (along > extent[n]) {
                        break;
                    }
                }
            }
            if (t == 2) {
                // 0x0048820F.
                At<float>(contact, 0xac) = Narrow(depth);
                StoreWord(contact, 0x70, BitsOf(cross[0]));
                StoreWord(contact, 0x74, BitsOf(cross[1]));
                StoreWord(contact, 0x78, BitsOf(cross[2]));
                return true;
            }
        }
    }

    return inside == 2;
}

// Original witness: TouchSpheres_6ec950
static unsigned char TouchSpheres(const void* first, const void* second,
                                  void* out) {

    const float alongX = Wide(At<float>(first, 0x00)) - At<float>(second, 0x00);
    const float alongY = Wide(At<float>(first, 0x04)) - At<float>(second, 0x04);
    const float alongZ = Wide(At<float>(first, 0x08)) - At<float>(second, 0x08);
    float apart[3];
    apart[0] = alongX;
    apart[1] = alongY;
    apart[2] = alongZ;

    const float gap = Root(static_cast<float>(
        Wide(alongY) * alongY + Wide(alongZ) * alongZ + Wide(alongX) * alongX));
    const float reach =
        Wide(At<float>(first, 0xa0)) + At<float>(second, 0xa0);

    unsigned char* const normal = static_cast<unsigned char*>(out) + 0x80;
    if (gap == 0.0f) {
        StoreWord(out, 0x80, 0u);
        StoreWord(out, 0x84, 0xbf800000u);
        StoreWord(out, 0x88, 0u);
        StoreWord(out, 0x70, At<unsigned>(first, 0x00));
        StoreWord(out, 0x70,
                         static_cast<float>(Wide(At<float>(first, 0xa0)) +
                                            At<float>(first, 0x04)));
        StoreWord(out, 0x70, At<unsigned>(first, 0x08));
        At<float>(out, 0x90) = -At<float>(first, 0xa0);
    } else {
        if (!(gap < reach)) {
            return 0;
        }
        Normalise3(apart, normal);
        const Real overlap = Wide(gap) - reach;
        At<float>(out, 0x90) = static_cast<float>(overlap);
        const Real reached = overlap + At<float>(second, 0xa0);
        At<float>(out, 0x70) =
            static_cast<float>(reached * At<float>(normal, 0x00) +
                               At<float>(second, 0x00));
        At<float>(out, 0x74) =
            static_cast<float>(reached * At<float>(normal, 0x04) +
                               At<float>(second, 0x04));
        At<float>(out, 0x78) =
            static_cast<float>(reached * At<float>(normal, 0x08) +
                               At<float>(second, 0x08));
    }

    if (first == out) {
        At<float>(normal, 0x00) =
            static_cast<float>(Wide(At<float>(normal, 0x00)) *
                               -1.0f);
        At<float>(out, 0x84) = static_cast<float>(
            Wide(At<float>(out, 0x84)) * -1.0f);
        At<float>(out, 0x88) = static_cast<float>(
            Wide(At<float>(out, 0x88)) * -1.0f);
    }
    return 0;
}

// Original witness: SegmentAgainstOrientedBox_6ed740
static bool SegmentAgainstOrientedBox(const float* start, const float* direction,
                                      const float* centre, const void* matrix,
                                      const float* extents, float* hit) {
    const float delta[3] = {start[0] - centre[0], start[1] - centre[1],
                            start[2] - centre[2]};
    const float from[3] = {start[0], start[1], start[2]};
    const float halfSize[3] = {extents[0], extents[1], extents[2]};

    const float extentSquared =
        static_cast<float>((halfSize[0] * halfSize[0] + halfSize[1] * halfSize[1]) +
                           halfSize[2] * halfSize[2]);
    const float extentLength =
        static_cast<float>(Root(extentSquared));

    const float deltaSquared = static_cast<float>(
        (delta[1] * delta[1] + delta[2] * delta[2]) + delta[0] * delta[0]);
    const Real length =
        Root(deltaSquared) + extentLength;

    float far[3];
    far[0] = static_cast<float>(length * direction[0] + from[0]);
    far[1] = static_cast<float>(length * direction[1] + from[1]);
    far[2] = static_cast<float>(length * direction[2] + from[2]);

    const float* const axes[3] = {
        static_cast<const float*>(matrix),
        reinterpret_cast<const float*>(static_cast<const unsigned char*>(matrix) + 0x10),
        reinterpret_cast<const float*>(static_cast<const unsigned char*>(matrix) + 0x20)};

    // The table is walked by a cursor the original keeps on the stack; the
    // barrier keeps GCC from folding the six element addresses into six
    // literals that the original never mentions.
    const float* normals = FaceNormals;


    for (unsigned face = 0; face < 6u; ++face) {
        const float* const unit = normals + face * 3u;
        float onFace[3];
        onFace[0] = unit[0] * halfSize[0];
        onFace[1] = unit[1] * halfSize[1];
        onFace[2] = unit[2] * halfSize[2];
        TransformPoint(onFace, matrix, onFace);

        float normal[3];
        Normalise3(onFace, normal);

        const Real facing =
            (static_cast<Real>(normal[0]) * direction[0] +
             static_cast<Real>(normal[1]) * direction[1]) +
            static_cast<Real>(normal[2]) * direction[2];
        if (facing > 0.0) {
            continue;
        }

        onFace[0] = static_cast<float>(onFace[0] + centre[0]);
        onFace[1] = static_cast<float>(onFace[1] + centre[1]);
        onFace[2] = static_cast<float>(onFace[2] + centre[2]);

        float meeting[3];
        float parameter;
        if (!SegmentPlaneParameter(from, far, onFace, normal,
                                                        meeting, &parameter)) {
            continue;
        }

        const Real offset[3] = {
            static_cast<Real>(meeting[0]) - onFace[0],
            static_cast<Real>(meeting[1]) - onFace[1],
            static_cast<Real>(meeting[2]) - onFace[2]};

        bool inside = true;
        for (unsigned axis = 0; axis < 3u; ++axis) {
            if (axis == (face >> 1)) {
                continue;
            }
            const float* const row = axes[axis];
            Real projection =
                (offset[2] * row[2] + offset[1] * row[1]) + offset[0] * row[0];
            if (projection < 0.0) {
                projection = -projection;
            }
            if (projection > halfSize[axis]) {
                inside = false;
                break;
            }
        }
        if (!inside) {
            continue;
        }

        hit[0] = meeting[0];
        hit[1] = meeting[1];
        hit[2] = meeting[2];
        return true;
    }
    return false;
}

static Real SphereExit(const float* centre, const float* point,
                       const float* direction, float radius) {
    const Real x=Wide(point[0])-centre[0], y=Wide(point[1])-centre[1],
                      z=Wide(point[2])-centre[2];
    const Real projection=(z*direction[2]+y*direction[1])+x*direction[0];
    const float twice=Narrow(projection+projection);
    const Real outside=((x*x+z*z)+y*y)-Wide(radius)*radius;
    if (outside>=0.0f) return 0.0f;
    const float discriminant=Narrow(Wide(twice)*twice-outside*4.0f);
    if (!(discriminant>=0.0f)) return 0.0f;
    return (Root(discriminant)-twice)*0.5f;
}
static Real SquaredDistance(const float* left, const float* right) {
    const Real z=Wide(left[2])-right[2], y=Wide(left[1])-right[1],
                      x=Wide(left[0])-right[0];
    return (x*x+y*y)+z*z;
}
static float Distance2D(const float* left, const float* right) {
    const Real z=Wide(left[2])-right[2], x=Wide(left[0])-right[0];
    return Narrow(Root(Narrow(x*x+z*z)));
}
static Real Distance3DRaw(const float* left, const float* right, bool xFirst) {
    const Real z=Wide(left[2])-right[2], y=Wide(left[1])-right[1],
                      x=Wide(left[0])-right[0];
    const float sum = Narrow(xFirst ? (x*x+z*z)+y*y : (z*z+x*x)+y*y);
    return Root(sum);
}
static float Distance3D(const float* left, const float* right, bool xFirst) {
    return Narrow(Distance3DRaw(left,right,xFirst));
}
static Real HeightAtPoint(const float* planePoint, const float* normal,
                          const float* query) {
    if (normal[1]==0.0f) return planePoint[1];
    const Real z=(Wide(query[2])-planePoint[2])*normal[2];
    const Real x=(Wide(query[0])-planePoint[0])*normal[0];
    return Wide(planePoint[1])-(z+x)/normal[1];
}

static bool BoxFaceAxesOverlap(BoxView first, BoxView second) {
    for (unsigned pass=0;pass<2;++pass) {
        const BoxView a=pass ? second:first, b=pass ? first:second;
        const Real dx=Wide(a.centre[0])-b.centre[0];
        const Real dy=Wide(a.centre[1])-b.centre[1];
        const float dz=Narrow(Wide(a.centre[2])-b.centre[2]);
        for (unsigned step=0;step<3;++step) {
            const unsigned axis=step==1 ? 2 : (step==2 ? 1 : 0);
            const float* normal=a.axes+4*axis;
            Real gap=Absolute((Wide(normal[2])*dz+Wide(normal[1])*dy)+dx*normal[0]);
            gap-=a.halfExtents[axis];
            for(unsigned row=0;row<3;++row) {
                const float* scaled=b.scaledAxes+4*row;
                const Real projection=row==2
                    ? (Wide(normal[2])*scaled[2]+Wide(normal[0])*scaled[0])+Wide(normal[1])*scaled[1]
                    : (Wide(normal[1])*scaled[1]+Wide(normal[2])*scaled[2])+Wide(normal[0])*scaled[0];
                gap-=Absolute(projection);
            }
            if (gap>0.0f) return false;
        }
    }
    return true;
}
static Real DistanceToLine2D(const float* point,const float* base,const float* other) {
    const float px=Narrow(Wide(point[0])-base[0]);
    const float py=Narrow(Wide(point[1])-base[1]);
    float edge[2]; edge[0]=Narrow(Wide(other[0])-base[0]);
    const Real ey=Wide(other[1])-base[1]; edge[1]=Narrow(ey);
    const float length=Narrow(Root(ey*edge[1]+Wide(edge[0])*edge[0]));
    ::nfs::math::NormalisePlanar(edge,edge);
    const float along=Narrow(Wide(py)*edge[1]+Wide(px)*edge[0]);
    const Real across=-Wide(edge[0])*py+Wide(px)*edge[1];
    if(along<0.0f) return Root(across*across+Wide(along)*along);
    if(along>length) {
        const Real over=Wide(along)-length;
        return Root(over*over+across*across);
    }
    return Absolute(across);
}
static float NearestEdgeDistance(const float* point,const unsigned char* vertices,
                          const signed char* count,unsigned stride,float limit) {
    float best=limit; int corners=*count;
    if(corners<=0) return best;
    for(int index=0;;) {
        const float* near=reinterpret_cast<const float*>(vertices+index*stride);
        ++index;
        const float* far=reinterpret_cast<const float*>(vertices+(index%corners)*stride);
        const float px=Narrow(Wide(point[0])-near[0]), py=Narrow(Wide(point[1])-near[1]);
        float unit[2]={Narrow(Wide(far[0])-near[0]),Narrow(Wide(far[1])-near[1])};
        const float length=Narrow(Root(Wide(unit[1])*unit[1]+Wide(unit[0])*unit[0]));
        ::nfs::math::NormalisePlanar(unit,unit);
        const float along=Narrow(Wide(py)*unit[1]+Wide(px)*unit[0]);
        const float perp=Narrow(-Wide(unit[0])*py+Wide(px)*unit[1]);
        Real distance;
        if(along<0.0f) distance=Root(Wide(perp)*perp+Wide(along)*along);
        else if(along>length) { const float over=Narrow(Wide(along)-length); distance=Root(Wide(over)*over+Wide(perp)*perp); }
        else distance=Absolute(perp);
        if(distance<best) { best=Narrow(distance); if(distance<limit) break; }
        corners=*count;
        if(index>=corners) break;
    }
    return best;
}
static float SegmentReach(const float* from,const float* to,float scale) {
    const Real x=Wide(from[0])-to[0],y=Wide(from[1])-to[1],z=Wide(from[2])-to[2];
    return Narrow(Root((z*z+x*x)+y*y)*scale);
}
static void ScaleAddThree(const float* direction,float scale,const float* origin,float* result) {
    result[0]=Narrow(Wide(scale)*direction[0]+origin[0]);
    result[1]=Narrow(Wide(scale)*direction[1]+origin[1]);
    result[2]=Narrow(Wide(scale)*direction[2]+origin[2]);
}
static int SegmentWithinRadius(const float* origin,const float* direction,const float* query,
                               float radius,float* nearest) {
    const float squaredRadius=Narrow(Wide(radius)*radius);
    if(SquaredDistance(origin,query)<squaredRadius) {
        for(unsigned i=0;i<3;++i) StoreWord(nearest,i*4,BitsOf(origin[i]));
        return 1;
    }
    float span[3];
    ::nfs::math::VectorNormalization::IntoGated(direction,span);
    float finish[3];
    ScaleAddThree(span,1000.0f,origin,finish);
    float inverse,delta[3];
    ::nfs::math::GuardedDifferenceAndInverseSquare(origin,finish,&inverse,delta);
    Project(query,origin,inverse,delta,span);
    if(SquaredDistance(query,span)<=squaredRadius) {
        for(unsigned i=0;i<3;++i) StoreWord(nearest,i*4,BitsOf(span[i]));
        return 2;
    }
    return 0;
}

static float ResolveDiagonalContact(const float* ends,const float* hit,float* normal,float* chosen) {
    const Real nz=Wide(ends[2])-hit[2],ny=Wide(ends[1])-hit[1],nx=Wide(ends[0])-hit[0];
    const Real fz=Wide(ends[6])-hit[2],fy=Wide(ends[5])-hit[1];
    const float fx=Narrow(Wide(ends[4])-hit[0]);
    const Real near=(nx*nx+ny*ny)+nz*nz,far=(Wide(fx)*fx+fy*fy)+fz*fz;
    const float* picked=far>near ? ends:ends+4;
    chosen[0]=picked[0];chosen[1]=picked[1];chosen[2]=picked[2];
    const Real facing=(Wide(normal[2])*(Wide(chosen[2])-hit[2])+Wide(normal[1])*(Wide(chosen[1])-hit[1]))+(Wide(chosen[0])-hit[0])*normal[0];
    Real weight=-facing;
    if(weight<0.0f) {normal[0]=-normal[0];normal[1]=-normal[1];normal[2]=-normal[2];weight=-weight;}
    const float depth=Narrow(weight);chosen[3]=depth;return depth;
}
static void AccumulateContactOffset(float* offset,const float* normal,float depth) {
    offset[0]=Narrow(Wide(normal[0])*depth+offset[0]);
    offset[1]=Narrow(Wide(normal[1])*depth+offset[1]);
    offset[2]=Narrow(Wide(normal[2])*depth+offset[2]);
}
static void BuildBoxCorners(const float* centre,const float* extents,const void* matrix,
                            const float* signs,float* corners) {
    const float ex=extents[0],ey=extents[1],ez=extents[2];
    const float cx=centre[0],cy=centre[1],cz=centre[2];
    for(unsigned i=0;i<8;++i) {
        const float* sign=signs+4*i;
        float scaled[4]={Narrow(Wide(ex)*sign[0]),Narrow(Wide(ey)*sign[1]),Narrow(Wide(ez)*sign[2]),0};
        float turned[4];::nfs::math::RotatePoint(scaled,matrix,turned);
        float* corner=corners+4*i;
        corner[0]=Narrow(Wide(cx)+turned[0]);corner[1]=Narrow(Wide(cy)+turned[1]);corner[2]=Narrow(Wide(cz)+turned[2]);corner[3]=1.0f;
    }
}
static void OffsetDiagonal(const float* near,const float* far,const float* offset,float* ends) {
    ends[0]=Narrow(Wide(offset[0])+near[0]);ends[1]=Narrow(Wide(offset[1])+near[1]);ends[2]=Narrow(Wide(offset[2])+near[2]);
    ends[4]=Narrow(Wide(offset[0])+far[0]);ends[5]=Narrow(Wide(offset[1])+far[1]);ends[6]=Narrow(Wide(offset[2])+far[2]);
}
static void SegmentDifferenceAndInverse(const float* start,const float* end,float* difference,float* inverse) {
    difference[0]=Narrow(Wide(end[0])-start[0]);difference[1]=Narrow(Wide(end[1])-start[1]);
    const Real z=Wide(end[2])-start[2];difference[2]=Narrow(z);
    const Real squared=(z*difference[2]+Wide(difference[0])*difference[0])+Wide(difference[1])*difference[1];
    *inverse=Narrow(Wide(1.0f)/squared);
}
static bool PointWithinRadiusStrict(const float* centre,const float* point,float radius) {
    const Real x=Wide(centre[0])-point[0],y=Wide(centre[1])-point[1],z=Wide(centre[2])-point[2];
    return Wide(radius)*radius>((z*z+y*y)+x*x);
}

static bool InsideRange(const float* low,const float* high,const float* point,float margin) {
    for(unsigned i=0;i<2;++i) {
        if(Wide(low[i])-margin>point[i])return false;
        if(margin+Wide(high[i])<point[i])return false;
    }
    return true;
}
static float OutlineDistance(const float* low,const float* high,const signed char* count,
                      const unsigned char* vertices,const float* point,bool outside,float limit) {
    if(!InsideRange(low,high,point,outside?limit:0.0f)) return outside?limit:0.0f;
    const bool withinBox=InsideRange(low,high,point,0.0f);
    const bool inside=withinBox && ::nfs::math::PointInsideRingOnStack(point,vertices,*count);
    if(inside==outside) return 0.0f;
    const float* first=reinterpret_cast<const float*>(vertices);
    const Real x=Wide(point[0])-first[0],y=Wide(point[1])-first[1];
    float best=outside?limit:Narrow(Root(y*y+x*x));
    int corners=*count;
    if(corners<=0)return best;
    for(int index=0;;) {
        const float* a=reinterpret_cast<const float*>(vertices+index*8u);++index;
        const float* b=reinterpret_cast<const float*>(vertices+(index%corners)*8u);
        const Real distance=DistanceToLine2D(point,a,b);
        if(distance<best)best=Narrow(distance);
        corners=*count;if(index>=corners)break;
    }
    return best;
}

static float LengthFour(const float* value) {
    const float sum=Narrow(((Wide(value[0])*value[0]+Wide(value[1])*value[1])+Wide(value[2])*value[2])+Wide(value[3])*value[3]);
    return Narrow(Root(sum));
}

static bool WithinEpsilon(float a,float b,float epsilon) {
    return (Wide(a)+epsilon>=b)&&(Wide(a)-epsilon<=b);
}
static bool BuildQuadPlanes(float* quad,float* planes,float* distances,float epsilon) {
    bool aligned=false;
    if(WithinEpsilon(quad[0],quad[12],epsilon)&&WithinEpsilon(quad[4],quad[8],epsilon)&&
       WithinEpsilon(quad[1],quad[5],epsilon)&&WithinEpsilon(quad[9],quad[13],epsilon)) aligned=true;
    else if(WithinEpsilon(quad[0],quad[4],epsilon)&&WithinEpsilon(quad[8],quad[12],epsilon)&&
            WithinEpsilon(quad[1],quad[13],epsilon)&&WithinEpsilon(quad[5],quad[9],epsilon)) {
        const float x=quad[0],y=quad[1],z=quad[2];
        quad[0]=quad[4];quad[1]=quad[5];quad[2]=quad[6];
        quad[4]=quad[8];quad[5]=quad[9];quad[6]=quad[10];
        quad[8]=quad[12];quad[9]=quad[13];quad[10]=quad[14];
        quad[12]=x;quad[13]=y;quad[14]=z;aligned=true;
    }
    if(aligned) {
        if(quad[0]>quad[4]) {const unsigned other=BitsOf(quad[4]);const Real own=quad[0];quad[4]=own;quad[8]=own;StoreWord(quad,0,other);StoreWord(quad,48,other);}
        if(quad[1]>quad[13]) {const unsigned other=BitsOf(quad[13]);const Real own=quad[1];quad[9]=own;quad[13]=own;StoreWord(quad,4,other);StoreWord(quad,20,other);}
    }
    for(unsigned i=0;i<4;++i) {
        const float* point=quad+4*i,*next=quad+4*((i+1u)&3u);float* plane=planes+4*i;
        const float x=Narrow(Wide(next[0])-point[0]),y=Narrow(Wide(next[1])-point[1]);
        plane[2]=0.0f;plane[1]=x;plane[0]=-y;
        ::nfs::math::NormaliseThreeBody(plane,plane);
        const float distance=Narrow((Wide(plane[1])*point[1]+Wide(plane[0])*point[0])+Wide(plane[2])*point[2]);
        distances[i]=-distance;
    }
    if(aligned) {distances[3]=quad[0];distances[0]=quad[5];distances[1]=quad[8];distances[2]=quad[13];}
    return aligned;
}

};
}

bool SegmentSphere(const float* from, const float* to,
                           const float* centre, float radius, float* result) {
    return WithPrecision([&]<class Real>() -> bool {
        return GeometryKernel<Real>::SegmentSphere(from,to,centre,radius,result);
    });
}

bool IntersectCircle(float first_x, float first_y, float second_x,
                               float second_y, float center_x, float center_y,
                               float radius, float* first, float* second) {
    return WithPrecision([&]<class Real>() -> bool {
        return GeometryKernel<Real>::IntersectCircle(first_x,first_y,second_x,second_y,center_x,center_y,radius,first,second);
    });
}

void* FitSphereAndBox(void* sphere, unsigned count,
                             const unsigned char* points, unsigned unused,
                             float* lowest, float* highest) {
    return WithPrecision([&]<class Real>() -> void* {
        return GeometryKernel<Real>::FitSphereAndBox(sphere,count,points,unused,lowest,highest);
    });
}

int IntersectThreePlanes(const float* third, const float* first,
                             const float* second, float* out) {
    return WithPrecision([&]<class Real>() -> int {
        return GeometryKernel<Real>::IntersectThreePlanes(third,first,second,out);
    });
}

bool CrossSegmentWithPlane(const float* point, const float* end,
                               const float* normal, float* out,
                               const float* start) {
    return WithPrecision([&]<class Real>() -> bool {
        return GeometryKernel<Real>::CrossSegmentWithPlane(point,end,normal,out,start);
    });
}

void Project(const float* query, const float* origin, float scale,
                    const float* delta, float* nearest) {
    return WithPrecision([&]<class Real>() -> void {
        return GeometryKernel<Real>::Project(query,origin,scale,delta,nearest);
    });
}

void SphereSurfaceRay(float* answer, const float* centre,
                                 float radius, const float* origin,
                                 const float* heading) {
    return WithPrecision([&]<class Real>() -> void {
        return GeometryKernel<Real>::SphereSurfaceRay(answer,centre,radius,origin,heading);
    });
}

bool SphereAgainstOrientedBox(void* sphere, void* box, void* contact) {
    return WithPrecision([&]<class Real>() -> bool {
        return GeometryKernel<Real>::SphereAgainstOrientedBox(sphere,box,contact);
    });
}

bool CollideSphereBox(void* sphere, const void* box, void* contact) {
    return WithPrecision([&]<class Real>() -> bool {
        return GeometryKernel<Real>::CollideSphereBox(sphere,box,contact);
    });
}

bool CollideBoxBox(void* first, void* second, void* contact) {
    return WithPrecision([&]<class Real>() -> bool {
        return GeometryKernel<Real>::CollideBoxBox(first,second,contact);
    });
}

unsigned char TouchSpheres(const void* first, const void* second,
                                  void* out) {
    return WithPrecision([&]<class Real>() -> unsigned char {
        return GeometryKernel<Real>::TouchSpheres(first,second,out);
    });
}

bool SegmentAgainstOrientedBox(const float* start, const float* direction,
                                      const float* centre, const void* matrix,
                                      const float* extents, float* hit) {
    return WithPrecision([&]<class Real>() -> bool {
        return GeometryKernel<Real>::SegmentAgainstOrientedBox(start,direction,centre,matrix,extents,hit);
    });
}

Calculation SphereExit(const float* centre, const float* point,
                       const float* direction, float radius) {
    return WithPrecision([&]<class Real>() -> Calculation {
        return GeometryKernel<Real>::SphereExit(centre,point,direction,radius);
    });
}

Calculation SquaredDistance(const float* left, const float* right) {
    return WithPrecision([&]<class Real>() -> Calculation {
        return GeometryKernel<Real>::SquaredDistance(left,right);
    });
}

float Distance2D(const float* left, const float* right) {
    return WithPrecision([&]<class Real>() -> float {
        return GeometryKernel<Real>::Distance2D(left,right);
    });
}

Calculation Distance3DRaw(const float* left, const float* right, bool xFirst) {
    return WithPrecision([&]<class Real>() -> Calculation {
        return GeometryKernel<Real>::Distance3DRaw(left,right,xFirst);
    });
}

float Distance3D(const float* left, const float* right, bool xFirst) {
    return WithPrecision([&]<class Real>() -> float {
        return GeometryKernel<Real>::Distance3D(left,right,xFirst);
    });
}

Calculation HeightAtPoint(const float* planePoint, const float* normal,
                          const float* query) {
    return WithPrecision([&]<class Real>() -> Calculation {
        return GeometryKernel<Real>::HeightAtPoint(planePoint,normal,query);
    });
}

bool BoxFaceAxesOverlap(BoxView first, BoxView second) {
    return WithPrecision([&]<class Real>() -> bool {
        return GeometryKernel<Real>::BoxFaceAxesOverlap(first,second);
    });
}

Calculation DistanceToLine2D(const float* point,const float* base,const float* other) {
    return WithPrecision([&]<class Real>() -> Calculation {
        return GeometryKernel<Real>::DistanceToLine2D(point,base,other);
    });
}

float NearestEdgeDistance(const float* point,const unsigned char* vertices,
                          const signed char* count,unsigned stride,float limit) {
    return WithPrecision([&]<class Real>() -> float {
        return GeometryKernel<Real>::NearestEdgeDistance(point,vertices,count,stride,limit);
    });
}

float SegmentReach(const float* from,const float* to,float scale) {
    return WithPrecision([&]<class Real>() -> float {
        return GeometryKernel<Real>::SegmentReach(from,to,scale);
    });
}

float ResolveDiagonalContact(const float* ends,const float* hit,float* normal,float* chosen) {
    return WithPrecision([&]<class Real>() -> float {
        return GeometryKernel<Real>::ResolveDiagonalContact(ends,hit,normal,chosen);
    });
}

void AccumulateContactOffset(float* offset,const float* normal,float depth) {
    return WithPrecision([&]<class Real>() -> void {
        return GeometryKernel<Real>::AccumulateContactOffset(offset,normal,depth);
    });
}
float OutlineDistance(const float* low,const float* high,const signed char* count,
                      const unsigned char* vertices,const float* point,bool outside,float limit) {
    return WithPrecision([&]<class Real>() -> float {
        return GeometryKernel<Real>::OutlineDistance(low,high,count,vertices,point,outside,limit);
    });
}

float LengthFour(const float* value) {
    return WithPrecision([&]<class Real>() -> float { return GeometryKernel<Real>::LengthFour(value); });
}

bool BuildQuadPlanes(float* quad,float* planes,float* distances,float epsilon) {
    return WithPrecision([&]<class Real>() -> bool {return GeometryKernel<Real>::BuildQuadPlanes(quad,planes,distances,epsilon);});
}
void ScaleAddThree(const float* direction,float scale,const float* origin,float* result) {
    return WithPrecision([&]<class Real>() -> void {GeometryKernel<Real>::ScaleAddThree(direction,scale,origin,result);});
}
void BuildBoxCorners(const float* centre,const float* extents,const void* matrix,const float* signs,float* corners) {
    return WithPrecision([&]<class Real>() -> void {GeometryKernel<Real>::BuildBoxCorners(centre,extents,matrix,signs,corners);});
}
void OffsetDiagonal(const float* near,const float* far,const float* offset,float* ends) {
    return WithPrecision([&]<class Real>() -> void {GeometryKernel<Real>::OffsetDiagonal(near,far,offset,ends);});
}
void SegmentDifferenceAndInverse(const float* start,const float* end,float* difference,float* inverse) {
    return WithPrecision([&]<class Real>() -> void {GeometryKernel<Real>::SegmentDifferenceAndInverse(start,end,difference,inverse);});
}
bool PointWithinRadiusStrict(const float* centre,const float* point,float radius) {
    return WithPrecision([&]<class Real>() -> bool {return GeometryKernel<Real>::PointWithinRadiusStrict(centre,point,radius);});
}
int SegmentWithinRadius(const float* origin,const float* direction,const float* query,float radius,float* nearest) {
    return WithPrecision([&]<class Real>() -> int {return GeometryKernel<Real>::SegmentWithinRadius(origin,direction,query,radius,nearest);});
}

}
