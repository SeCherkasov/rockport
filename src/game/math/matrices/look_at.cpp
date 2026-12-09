#include "game/math/calculation.h"
#include <bit>
#include "game/math/matrices/matrix.h"
#include "core/hook.h"
#include "core/original.h"
namespace nfs::math {
void NormaliseThree(float*, const float*);
void CrossIntoFirst(float*, const float*, const float*);
}
namespace nfs::render {
void* NFS_STDCALL MatrixMultiply_7e7d5e(void*, const void*, const void*);
}
namespace nfs::math {
// 0x006CF0A0, 396 bytes.  Builds a look-at frame into the first argument: the
// forward vector is the target less the eye, the sideways one is the negated
// up crossed into it, and the up one is rebuilt from those two.  The frame is
// then multiplied by a translation of the negated eye, which is where
// D3DXMatrixMultiply (reached through the thunk at 0x007E7D5E) comes in.
void BuildLookAtMatrix(void* result, const float* eye,
                             const float* target, const float* up) {
    WithPrecision([&]<class Real> {
    struct alignas(16) Scratch {
        float forward[3];
        float rising[3];
        float sideways[3];
        unsigned roundedZ;
        alignas(16) float shift[16];
    } scratch;
    static_assert(__builtin_offsetof(Scratch, rising) == 12);
    static_assert(__builtin_offsetof(Scratch, sideways) == 24);
    static_assert(__builtin_offsetof(Scratch, roundedZ) == 36);
    static_assert(__builtin_offsetof(Scratch, shift) == 48);

    // 0x006CF0AF..DD: all three differences are live before the Z DWORD
    // rounding and raw copy, followed by the X and Y rounding points.
#if defined(__x86_64__)
    const Real dx = Real(target[0]) - eye[0];
    const Real dy = Real(target[1]) - eye[1];
    const Real dz = Real(target[2]) - eye[2];
    scratch.forward[2] = static_cast<float>(dz);
    scratch.forward[0] = static_cast<float>(dx);
    scratch.forward[1] = static_cast<float>(dy);
#else
    asm volatile("flds 0(%[target])\n\t"
                 "fsubs 0(%[eye])\n\t"
                 "flds 4(%[target])\n\t"
                 "fsubs 4(%[eye])\n\t"
                 "flds 8(%[target])\n\t"
                 "fsubs 8(%[eye])\n\t"
                 "fstps 36(%[scratch])\n\t"
                 "movl 36(%[scratch]), %%eax\n\t"
                 "fxch %%st(1)\n\t"
                 "movl %%eax, 8(%[scratch])\n\t"
                 "fstps 0(%[scratch])\n\t"
                 "fstps 4(%[scratch])"
                 :
                 : [target] "r"(target), [eye] "r"(eye),
                   [scratch] "r"(&scratch)
                 : "eax", "memory", "st", "st(1)", "st(2)");
#endif
    math::NormaliseThree(scratch.forward, scratch.forward);

    // 0x006CF0E9..118: the negated up vector uses the same three-slot
    // pipeline, including the separate rounded Z word.
#if defined(__x86_64__)
    const volatile Calculation ux = -Calculation(up[0]);
    const volatile Calculation uy = -Calculation(up[1]);
    const volatile Calculation uz = -Calculation(up[2]);
    scratch.rising[2] = static_cast<float>(uz);
    scratch.rising[0] = static_cast<float>(ux);
    scratch.rising[1] = static_cast<float>(uy);
#else
    asm volatile("flds 0(%[up])\n\t"
                 "fchs\n\t"
                 "flds 4(%[up])\n\t"
                 "fchs\n\t"
                 "flds 8(%[up])\n\t"
                 "fchs\n\t"
                 "fstps 36(%[scratch])\n\t"
                 "movl 36(%[scratch]), %%eax\n\t"
                 "fxch %%st(1)\n\t"
                 "movl %%eax, 20(%[scratch])\n\t"
                 "fstps 12(%[scratch])\n\t"
                 "fstps 16(%[scratch])"
                 :
                 : [up] "r"(up), [scratch] "r"(&scratch)
                 : "eax", "memory", "st", "st(1)", "st(2)");
#endif
    math::CrossIntoFirst(scratch.sideways, scratch.rising, scratch.forward);
    math::CrossIntoFirst(scratch.rising, scratch.forward, scratch.sideways);
    math::NormaliseThree(scratch.sideways, scratch.sideways);
    math::NormaliseThree(scratch.rising, scratch.rising);

    // 0x006CF14F..217: only sideways X passes through x87 here. The other
    // components and matrix constants are raw words, including NaN payloads.
    // Read the eye for translation only after publishing the rotation frame.
#if defined(__x86_64__)
    using Word = unsigned __attribute__((may_alias));
    auto* output = static_cast<volatile Word*>(result);
    const auto* axes = reinterpret_cast<const volatile Word*>(&scratch);
    volatile Calculation sidewaysX = scratch.sideways[0];
    output[0] = std::bit_cast<unsigned>(static_cast<float>(sidewaysX));
    output[1] = axes[3];
    output[4] = axes[7];
    output[5] = axes[4];
    output[6] = axes[1];
    output[8] = axes[8];
    output[2] = axes[0];
    output[9] = axes[5];
    output[3] = 0;
    output[7] = 0;
    output[10] = axes[2];
    output[11] = 0;
    output[12] = 0;
    output[13] = 0;
    output[14] = 0;
    output[15] = 0x3f800000;
    // The eye is deliberately reread after publishing the rotation frame.
    const auto* translation = reinterpret_cast<const volatile float*>(eye);
    for (unsigned i = 0; i != 16; ++i) scratch.shift[i] = 0.0f;
    const volatile Calculation eyeX = -Calculation(translation[0]);
    scratch.shift[12] = static_cast<float>(eyeX);
    const volatile Calculation eyeY = -Calculation(translation[1]);
    scratch.shift[13] = static_cast<float>(eyeY);
    const volatile Calculation eyeZ = -Calculation(translation[2]);
    scratch.shift[14] = static_cast<float>(eyeZ);
    scratch.shift[0] = scratch.shift[5] = scratch.shift[10] = scratch.shift[15] = 1.0f;
#else
    asm volatile("flds 24(%[scratch])\n\t"
                 "movl 12(%[scratch]), %%edx\n\t"
                 "fstps 0(%[result])\n\t"
                 "movl 0(%[scratch]), %%ecx\n\t"
                 "movl %%edx, 4(%[result])\n\t"
                 "movl 28(%[scratch]), %%edx\n\t"
                 "movl %%edx, 16(%[result])\n\t"
                 "movl 16(%[scratch]), %%edx\n\t"
                 "movl %%edx, 20(%[result])\n\t"
                 "movl 4(%[scratch]), %%edx\n\t"
                 "movl %%edx, 24(%[result])\n\t"
                 "movl 32(%[scratch]), %%edx\n\t"
                 "movl %%edx, 32(%[result])\n\t"
                 "movl 20(%[scratch]), %%edx\n\t"
                 "movl %%ecx, 8(%[result])\n\t"
                 "xorl %%ecx, %%ecx\n\t"
                 "movl %%edx, 36(%[result])\n\t"
                 "movl 8(%[scratch]), %%edx\n\t"
                 "movl %%ecx, 12(%[result])\n\t"
                 "movl %%ecx, 28(%[result])\n\t"
                 "movl %%edx, 40(%[result])\n\t"
                 "movl %%ecx, 44(%[result])\n\t"
                 "movl %%ecx, 48(%[result])\n\t"
                 "movl %%ecx, 52(%[result])\n\t"
                 "movl %%ecx, 56(%[result])\n\t"
                 "movl $0x3f800000, 60(%[result])\n\t"
                 "flds 0(%[eye])\n\t"
                 "fchs\n\t"
                 "movl %%ecx, 52(%[scratch])\n\t"
                 "fstps 96(%[scratch])\n\t"
                 "movl %%ecx, 56(%[scratch])\n\t"
                 "flds 4(%[eye])\n\t"
                 "movl %%ecx, 60(%[scratch])\n\t"
                 "fchs\n\t"
                 "movl %%ecx, 64(%[scratch])\n\t"
                 "fstps 100(%[scratch])\n\t"
                 "movl %%ecx, 72(%[scratch])\n\t"
                 "flds 8(%[eye])\n\t"
                 "movl %%ecx, 76(%[scratch])\n\t"
                 "movl %%ecx, 80(%[scratch])\n\t"
                 "fchs\n\t"
                 "movl %%ecx, 84(%[scratch])\n\t"
                 "fstps 104(%[scratch])\n\t"
                 "movl %%ecx, 92(%[scratch])\n\t"
                 "movl $0x3f800000, 48(%[scratch])\n\t"
                 "movl $0x3f800000, 68(%[scratch])\n\t"
                 "movl $0x3f800000, 88(%[scratch])\n\t"
                 "movl $0x3f800000, 108(%[scratch])"
                 :
                 : [scratch] "r"(&scratch), [result] "r"(result), [eye] "r"(eye)
                 : "ecx", "edx", "cc", "memory", "st");

#endif
    using MultiplyFn = void* NFS_STDCALL(void* product, const void* left,
                                         const void* right);
    ::nfs::Named<MultiplyFn>(&::nfs::render::MatrixMultiply_7e7d5e)(
        result, scratch.shift, result);
    });
}
}  // namespace nfs::math
namespace nfs::sweep29 {
void BuildLookAtFrame_6cf0a0(void* result, const float* eye,
    const float* target, const float* up) {
    math::BuildLookAtMatrix(result, eye, target, up);
}
}
NFS_BIND_CODE(0x006cf0a0, nfs::sweep29::BuildLookAtFrame_6cf0a0);
NFS_DIAGNOSTIC_CODE(0x006cf0a0, nfs::sweep29::BuildLookAtFrame_6cf0a0);
