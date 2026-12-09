#include "game/render/scene/frustum.h"
#if !defined(__x86_64__)
#include "core/hook.h"
#endif
#include "core/original.h"
#include "core/preserve.h"
#include "game/math/native_transcendentals.h"
#include "game/math/calculation.h"
#include "game/math/geometry/geometry_kernels.h"

// 0x006C8CD0 -- build a frustum out of a 4x4 matrix.
//
// The one argument is sixteen floats, read as four rows of four. The six
// clipping planes are the classic combinations of the fourth column with each
// of the first three:
//
//     plane 0 = column 3 - column 0      plane 1 = column 0 + column 3
//     plane 2 = column 3 - column 1      plane 3 = column 1 + column 3
//     plane 4 = column 3 - column 2      plane 5 = column 2 + column 3
//
// where "column k" means the four words at offsets k, k+4, k+8 and k+12 of the
// matrix. Every one of the twenty-four is rounded to float on its way into the
// frame (`fstp DWORD PTR [esp+0x1c]` on 0x006C8DE7 and twenty-three more like
// it) and copied out of it as a word, so `Narrow` stands where the original's
// store does.
//
// The planes are then normalised in place by the loop at 0x006C8F40: the
// length of the first three components, `1.0f` from the image divided by it,
// and all four components scaled. The reciprocal is never stored -- `fdivr
// DWORD PTR ds:0x89096C` leaves it on the register stack for the four
// multiplies -- so it stays wide here as well.
//
// What the object gets is three things. The six normalised planes go to
// +0x00..+0x5F, sixteen bytes each. Six sign words follow at +0x60: bit 0 for
// a negative x, bit 1 for y, bit 2 for z, which is the usual index of the
// box corner nearest a plane. The mask the original reads them with is
// `test ah,0x5` with `jp` over the `mov`, so an unordered compare lands on the
// same branch as "greater" and "equal" and leaves the bit clear -- which is
// what `< 0.0f` does in C++ as well.
//
// The eight corner points go to +0x78, three floats each. Each is the meeting
// point of three planes, one from each opposing pair, chosen by the low three
// bits of the counter: bit 0 picks between planes 4 and 5, bit 1 between 3 and
// 2, bit 2 between 0 and 1. The helper at 0x006C88D0 takes those three in eax,
// edx and ecx and the destination in edi, which is why the call below goes
// through a thunk of its own.
//
// The answer is the object, in eax (`mov eax,esi` on 0x006C9391).

namespace nfs::render {
namespace {



// One rounding to float, forced through memory. Naming the type is not enough
// at -O3: a value the compiler is free to keep on the register stack stays
// eighty bits wide, and the original's `fstp DWORD PTR` does not.
template<class Real> inline float Narrow(Real wide) {
    volatile float slot = static_cast<float>(wide);
    return slot;
}

// 0x006C88D0 takes four arguments and none of them on the stack: the three
// planes in eax, edx and ecx and the destination in edi. No convention GCC
// knows carries that set, and the register argument that matters most is edi,
// which is callee-saved -- so the call goes through a naked head the same way
// core/preserve.h's NFS_PASS_* family does it. ebx holds the target because
// every other scratch register is already an argument here.
#if defined(__x86_64__)
int MeetThreePlanes(const float* a, const float* b, const float* c, float* out) {
    return math::geometry::IntersectThreePlanes(a,b,c,out);
}
#else
__attribute__((naked)) int
MeetThreePlanes([[maybe_unused]] const float* inEax,
                [[maybe_unused]] const float* inEdx,
                [[maybe_unused]] const float* inEcx,
                [[maybe_unused]] float* inEdi) {
    __asm__ volatile("push %%ebx\n\t"
                     "push %%edi\n\t"
                     "mov " NFS_ASM_IMM(0) ", %%ebx\n\t"
                     "mov 0xc(%%esp), %%eax\n\t"
                     "mov 0x10(%%esp), %%edx\n\t"
                     "mov 0x14(%%esp), %%ecx\n\t"
                     "mov 0x18(%%esp), %%edi\n\t"
                     "call *%%ebx\n\t"
                     "pop %%edi\n\t"
                     "pop %%ebx\n\t"
                     "ret" ::"i"(0x006c88d0u));
    __builtin_unreachable();
}
#endif

}  // namespace

Frustum* Frustum::Build(const void* matrix) {
    return math::WithPrecision([&]<class Real>() -> Frustum* {
    const float* const m = static_cast<const float*>(matrix);

    float plane[6][4];

    plane[0][0] = Narrow(Real(m[3]) - m[0]);
    plane[0][1] = Narrow(Real(m[7]) - m[4]);
    plane[0][2] = Narrow(Real(m[11]) - m[8]);
    plane[0][3] = Narrow(Real(m[15]) - m[12]);

    plane[1][0] = Narrow(Real(m[0]) + m[3]);
    plane[1][1] = Narrow(Real(m[4]) + m[7]);
    plane[1][2] = Narrow(Real(m[8]) + m[11]);
    plane[1][3] = Narrow(Real(m[12]) + m[15]);

    plane[2][0] = Narrow(Real(m[3]) - m[1]);
    plane[2][1] = Narrow(Real(m[7]) - m[5]);
    plane[2][2] = Narrow(Real(m[11]) - m[9]);
    plane[2][3] = Narrow(Real(m[15]) - m[13]);

    plane[3][0] = Narrow(Real(m[1]) + m[3]);
    plane[3][1] = Narrow(Real(m[5]) + m[7]);
    plane[3][2] = Narrow(Real(m[9]) + m[11]);
    plane[3][3] = Narrow(Real(m[13]) + m[15]);

    plane[4][0] = Narrow(Real(m[3]) - m[2]);
    plane[4][1] = Narrow(Real(m[7]) - m[6]);
    plane[4][2] = Narrow(Real(m[11]) - m[10]);
    plane[4][3] = Narrow(Real(m[15]) - m[14]);

    plane[5][0] = Narrow(Real(m[2]) + m[3]);
    plane[5][1] = Narrow(Real(m[6]) + m[7]);
    plane[5][2] = Narrow(Real(m[10]) + m[11]);
    plane[5][3] = Narrow(Real(m[14]) + m[15]);

    for (int index = 0; index < 6; ++index) {
        const float x = plane[index][0];
        const float y = plane[index][1];
        const float z = plane[index][2];
        const float w = plane[index][3];

        const Real length =
            ::nfs::SquareRoot((Real(x) * x + Real(y) * y) + Real(z) * z);
        const Real scale = Real(1) / length;

        plane[index][0] = Narrow(scale * x);
        plane[index][1] = Narrow(scale * y);
        plane[index][2] = Narrow(scale * z);
        plane[index][3] = Narrow(scale * w);
    }

    planes[0][0] = plane[0][0];
    planes[0][1] = plane[0][1];
    planes[0][2] = plane[0][2];
    planes[0][3] = plane[0][3];
    planes[1][0] = plane[1][0];
    planes[1][1] = plane[1][1];
    planes[1][2] = plane[1][2];
    planes[1][3] = plane[1][3];
    planes[2][0] = plane[2][0];
    planes[2][1] = plane[2][1];
    planes[2][2] = plane[2][2];
    planes[2][3] = plane[2][3];
    planes[3][0] = plane[3][0];
    planes[3][1] = plane[3][1];
    planes[3][2] = plane[3][2];
    planes[3][3] = plane[3][3];
    planes[4][0] = plane[4][0];
    planes[4][1] = plane[4][1];
    planes[4][2] = plane[4][2];
    planes[4][3] = plane[4][3];
    planes[5][0] = plane[5][0];
    planes[5][1] = plane[5][1];
    planes[5][2] = plane[5][2];
    planes[5][3] = plane[5][3];

    for (unsigned index = 0; index < 6u; ++index) {
        unsigned sign = 0u;
        if (plane[index][0] < 0.0f) {
            sign |= 1u;
        }
        if (plane[index][1] < 0.0f) {
            sign |= 2u;
        }
        if (plane[index][2] < 0.0f) {
            sign |= 4u;
        }
        signMasks[index] = sign;
    }

    for (int corner = 0; corner < 8; ++corner) {
        const float* const nearFar = (corner & 1) ? plane[4] : plane[5];
        const float* const topBottom = (corner & 2) ? plane[3] : plane[2];
        const float* const leftRight = (corner & 4) ? plane[0] : plane[1];
        MeetThreePlanes(leftRight, nearFar, topBottom,
                        &corners[corner][0]);
    }

    return this;
    });
}

void* NFS_THISCALL BuildFrustumFromMatrix_6c8cd0(void* self, const void* matrix) {
    return static_cast<Frustum*>(self)->Build(matrix);
}

}  // namespace nfs::render

#if !defined(__x86_64__)
NFS_BIND_CODE(0x006c8cd0, nfs::render::BuildFrustumFromMatrix_6c8cd0);
NFS_DIAGNOSTIC_CODE(0x006c8cd0, nfs::render::BuildFrustumFromMatrix_6c8cd0);

#endif
