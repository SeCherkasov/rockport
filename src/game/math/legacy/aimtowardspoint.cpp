#include "core/original_data/shared/angular_and_sample_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void PublishUnitVector_40feb0(const float* source, float* destination);
}  // namespace nfs::math



namespace nfs::math {

// math/vecsmall.cpp, math/vecmid.cpp, math/geom2.cpp, math/geom6.cpp,
// math/geom7.cpp, math/geom8.cpp, math/geom17.cpp, math/rawmath.cpp,
// math/fields2.cpp -- all ours already, so they are called by name.

void ComposeQuaternions(const float* first, const float* second,
                        float* result);
void PerpendicularToLargestAxis(const float* source, float* result);
void AxisAngleToQuaternion(const float* axis, float angle, float* result);
float AngleBetweenVectors(const float* first, const float* second);

}  // namespace nfs::math

namespace nfs::math {

void TransformVector_401670(const void* vector, const void* matrix, void* out);

}  // namespace nfs::math

namespace nfs::sweep21 {

// math/normalisefourinplace.cpp -- 0x00488680.
long double NFS_THISCALL NormaliseThreeInPlace(float* self);

}  // namespace nfs::sweep21

namespace nfs::sweep38 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(self) + offset);
}

// A float the original loads with `fld DWORD PTR ds:<address>`.
float Constant(unsigned address) { return *::nfs::OpaqueAt<const float>(address); }
using PointerQueryFn = void* NFS_THISCALL(void*);

float SquareRootInline(float value) {
    float result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
}

void* const* VirtualTableOf(const void* object) {
    return *reinterpret_cast<void* const* const*>(object);
}

}  // namespace

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using ::nfs::math::SquareRootRawFn;
namespace {

// ---------------------------------------------------------------------------
// 0x0048AF30: turn the attached body towards a point and hand it the offset
// that is left.
//
// The flag argument is read as a single byte before the frame is opened, and
// when it is clear the whole turning half is skipped and only the tail runs.
// The tail is not a copy of the turning half: it asks the body for its basis
// again, after the turn, and the offset it publishes is measured against that
// new basis.
//
// Three x87 branches, all read off the bytes:
//
//  * `fcomp 0.0; test ah,0x41; jne` leaves iff C0 or C3 is set -- less, equal
//    or unordered -- so the axis has to normalise to something strictly
//    positive for the turn to happen. Written `!(length > 0.0f)`, which is
//    what a NaN gives;
//  * `fld 0.0; fucompp; test ah,0x44; jnp` leaves only on an exact equality:
//    C3 alone is odd parity, while unordered sets C3 and C2 together and is
//    even. Written `length == 0.0f`, false for a NaN, as the original has it.
//
// The two normalised vectors are handed to 0x0048AD40 in the order the pushes
// give them (the axis first, the offset second) and its answer is composed
// onto whatever the body's slot at +0x20 returns, in that order, before the
// slot at +0x24 is handed the result. All five indirect calls are by slot and
// none of the five targets is ours.

using TakePointerSlotFn = void NFS_THISCALL(void*, const void*);

}  // namespace

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using TransformVector_401670Fn = decltype(
    ::nfs::math::TransformVector_401670);

void NFS_THISCALL AimTowardsPoint_48af30(void* self, const float* target,
                                         bool turn) {
    if (turn) {
        float basis[4];
        float axis[4];
        void* const held = At<void*>(self, 0x10u);
        void* const heldFrame =
            reinterpret_cast<PointerQueryFn*>(VirtualTableOf(held)[0x18u / 4u])(
                held);
        ::nfs::Named<TransformVector_401670Fn>(&::nfs::math::TransformVector_401670)(
            static_cast<const unsigned char*>(self) + 4, heldFrame, basis);
        axis[0] = basis[0];
        axis[1] = basis[1];
        axis[2] = basis[2];

        if (::nfs::sweep21::NormaliseThreeInPlace(axis) >
            Constant(NFS_AT(sharedFloatZero))) {
            void* const anchored = At<void*>(self, 0x10u);
            const float* const origin = static_cast<const float*>(
                reinterpret_cast<PointerQueryFn*>(
                    VirtualTableOf(anchored)[0x0u / 4u])(anchored));

            float offset[4];
            offset[0] = target[0] - origin[0];
            offset[1] = target[1] - origin[1];
            offset[2] = target[2] - origin[2];

            if (::nfs::sweep21::NormaliseThreeInPlace(offset) !=
                Constant(NFS_AT(sharedFloatZero))) {
                float turnQuaternion[4];
                ::nfs::CodeAt<void NFS_THISCALL(void*, const float*,
                                                    const float*)>(0x0048ad40u)(turnQuaternion, axis, offset);

                void* const carrier = At<void*>(self, 0x10u);
                const float* const current = static_cast<const float*>(
                    reinterpret_cast<PointerQueryFn*>(
                        VirtualTableOf(carrier)[0x20u / 4u])(carrier));

                float composed[4];
                ::nfs::math::ComposeQuaternions(current, turnQuaternion,
                                                composed);

                void* const receiver = At<void*>(self, 0x10u);
                reinterpret_cast<TakePointerSlotFn*>(
                    VirtualTableOf(receiver)[0x24u / 4u])(receiver, composed);
            }
        }
    }

    void* const settled = At<void*>(self, 0x10u);
    void* const frame = reinterpret_cast<PointerQueryFn*>(
        VirtualTableOf(settled)[0x18u / 4u])(settled);

    float placed[4];
    ::nfs::Named<TransformVector_401670Fn>(&::nfs::math::TransformVector_401670)(
        static_cast<const unsigned char*>(self) + 4, frame, placed);

    float remainder[4];
    remainder[0] = target[0] - placed[0];
    remainder[1] = target[1] - placed[1];
    remainder[2] = target[2] - placed[2];

    void* const sink = At<void*>(self, 0x10u);
    reinterpret_cast<TakePointerSlotFn*>(VirtualTableOf(sink)[0x4u / 4u])(
        sink, remainder);
}

// ---------------------------------------------------------------------------
// 0x0048BF50: two spheres against each other -- true when they overlap, with
// the contact point, the normal and the depth left in the third argument.
//
// THE DEGENERATE ARM IS REPRODUCED WITH ITS FAULT. When the two centres
// coincide exactly the original writes three different values one after
// another into the SAME slot at +0x70 -- the raw first coordinate, then the
// sum of the radius and the second coordinate, then the raw third -- so only
// the last of the three survives and +0x74 and +0x78 keep whatever they held.
// The three stores are at 0x0048BFF5, 0x0048C001 and 0x0048C007 and every one
// of them is `[esi+0x70]`, checked in the bytes with objdump and not in the
// listing. It is almost certainly a typing slip in the original for +0x70,
// +0x74, +0x78, but the game runs on what the original does and not on what it
// meant, so it is written out the same way here.
//
// The two x87 branches are read off the bytes:
//
//  * `fucompp; test ah,0x44; jp` past the arm: C3 alone is odd parity, so the
//    arm is entered only on an exact equality and an unordered pair (C3 and C2
//    together, even) takes the jump. Written `distance == 0.0f`;
//  * `fcomp; test ah,0x5; jp` out of the function: even parity is C0 clear
//    (not less) or C0 and C2 both set (unordered). Written
//    `!(distance < sum)`, which answers false for a NaN as the original does.
//
// The squared length is summed in the original's order -- y, then z, then x.
// The three -1.0 multiplications at the end read ds:0x00890DA8 rather than a
// literal, and the normal's fourth word is the flag at +0x9E, set to one when
// the first argument and the destination are the same object.

bool SphereContact_48bf50(const void* first, const void* second, void* out) {
    float delta[4];
    delta[0] = At<float>(first, 0x0u) - At<float>(second, 0x0u);
    delta[1] = At<float>(first, 0x4u) - At<float>(second, 0x4u);
    delta[2] = At<float>(first, 0x8u) - At<float>(second, 0x8u);

    const float distance = ::nfs::Named<SquareRootRawFn>(&::nfs::math::SquareRootRaw)(
        delta[1] * delta[1] + delta[2] * delta[2] + delta[0] * delta[0]);
    const float sum = At<float>(first, 0x90u) + At<float>(second, 0x90u);

    if (distance == 0.0f) {
        At<unsigned>(out, 0x80u) = 0x00000000u;
        At<unsigned>(out, 0x84u) = 0xbf800000u;
        At<unsigned>(out, 0x88u) = 0x00000000u;

        ::nfs::StoreWord(out, 0x70u, At<unsigned>(first, 0x0u));
        ::nfs::StoreWord(out, 0x70u,
                         At<float>(first, 0x90u) + At<float>(first, 0x4u));
        At<unsigned>(out, 0x70u) = At<unsigned>(first, 0x8u);

        At<float>(out, 0xacu) = -At<float>(first, 0x90u);
    } else {
        if (!(distance < sum)) {
            return false;
        }

        float* const normal = &At<float>(out, 0x80u);
        // CodeAt: 0x0040FEB0 is ours (math/vecnormalise.cpp) and the
        // original asks for it by address.
        ::nfs::Named<void(const float*, float*)>(&::nfs::math::PublishUnitVector_40feb0)(delta,
                                                               normal);

        const float depth = distance - sum;
        At<float>(out, 0xacu) = depth;

        const float reach = depth + At<float>(second, 0x90u);
        At<float>(out, 0x70u) = reach * normal[0] + At<float>(second, 0x0u);
        At<float>(out, 0x74u) = reach * normal[1] + At<float>(second, 0x4u);
        At<float>(out, 0x78u) = reach * normal[2] + At<float>(second, 0x8u);
    }

    if (first != out) {
        float* const normal = &At<float>(out, 0x80u);
        normal[0] = normal[0] * Constant(NFS_AT(earlySharedFloatNegativeOne));
        At<unsigned short>(out, 0x9eu) = 0u;
        At<float>(out, 0x84u) = At<float>(out, 0x84u) * Constant(NFS_AT(earlySharedFloatNegativeOne));
        At<float>(out, 0x88u) = At<float>(out, 0x88u) * Constant(NFS_AT(earlySharedFloatNegativeOne));
    } else {
        At<unsigned short>(out, 0x9eu) = 1u;
    }
    return true;
}

// ---------------------------------------------------------------------------
// 0x0048DC80: the shortest rotation that takes the first direction onto the
// second, written out as a quaternion.
//
// Both arguments are normalised in place first, with the square root inline
// (fsqrt, not the call at 0x005C5E80) and the reciprocal taken as
// ds:0x0089096C divided by the length, so the three products are by the
// reciprocal and not divisions.
//
// The dot product is summed in the original's order: the third term, then the
// first, then the second.
//
// Two x87 branches, both read off the bytes:
//
//  * `fcom ds:0x008955A0; test ah,0x41; jne` past the identity arm, so the
//    identity is written only when the dot product is STRICTLY greater than
//    0.99999 and an unordered pair goes on rather than stopping. Written
//    `dot > ...`, false for a NaN;
//  * `fcomp ds:0x00895400; test ah,0x5; jp` to the cross-product arm on even
//    parity of C0 and C2 -- not less, or unordered -- so the half-turn arm is
//    reached only on a strict `dot < -0.99999`. Written that way round.
//
// The half turn is by pi, pushed as the immediate 0x40490FDB; 3.14159274f is
// the decimal that rounds to exactly that word.

void RotationBetweenVectors_48dc80(const float* from, const float* to,
                                   float* out) {
    const float fromScale =
        Constant(NFS_AT(sharedUnitAndBaseInterface)) /
        SquareRootInline(from[0] * from[0] + from[1] * from[1] +
                         from[2] * from[2]);
    float a[3];
    a[0] = fromScale * from[0];
    a[1] = fromScale * from[1];
    a[2] = fromScale * from[2];

    const float toScale =
        Constant(NFS_AT(sharedUnitAndBaseInterface)) /
        SquareRootInline(to[0] * to[0] + to[1] * to[1] + to[2] * to[2]);
    float b[3];
    b[0] = toScale * to[0];
    b[1] = toScale * to[1];
    b[2] = toScale * to[2];

    const float dot = b[2] * a[2] + b[0] * a[0] + b[1] * a[1];

    if (dot > Constant(NFS_AT(rdata_008955A0))) {
        unsigned* const words = reinterpret_cast<unsigned*>(out);
        words[0] = 0u;
        words[1] = 0u;
        words[2] = 0u;
        words[3] = 0x3f800000u;
        return;
    }

    if (dot < Constant(NFS_AT(quaternionAndJoint))) {
        float sideways[3];
        ::nfs::math::PerpendicularToLargestAxis(a, sideways);
        ::nfs::math::AxisAngleToQuaternion(sideways, 3.14159274f, out);
        return;
    }

    float axis[3];
    axis[0] = b[2] * a[1] - b[1] * a[2];
    axis[1] = a[2] * b[0] - b[2] * a[0];
    axis[2] = b[1] * a[0] - b[0] * a[1];
    const float angle = ::nfs::math::AngleBetweenVectors(a, b);
    ::nfs::math::AxisAngleToQuaternion(axis, angle, out);
}

}  // namespace nfs::sweep38

NFS_BIND_CODE(0x0048af30, nfs::sweep38::AimTowardsPoint_48af30);
NFS_DIAGNOSTIC_CODE(0x0048af30, nfs::sweep38::AimTowardsPoint_48af30);
NFS_BIND_CODE(0x0048bf50, nfs::sweep38::SphereContact_48bf50);
NFS_DIAGNOSTIC_CODE(0x0048bf50, nfs::sweep38::SphereContact_48bf50);
NFS_BIND_CODE(0x0048dc80, nfs::sweep38::RotationBetweenVectors_48dc80);
NFS_DIAGNOSTIC_CODE(0x0048dc80, nfs::sweep38::RotationBetweenVectors_48dc80);
