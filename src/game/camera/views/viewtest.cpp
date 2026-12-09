#if defined(__i386__)
#include "core/original_data/shared/angular_and_sample_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/camera/controllers/camera_frame_state.h"
#include "game/camera/controllers/ice_manager.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/camera/controllers/ice_manager_storage.h"

namespace nfs::math {
void* eMulVector3(void* result, const void* matrix, const void* vector);;
using eMulVector3Fn = void*(void* result, const void* matrix, const void* vector);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::camera {
void* InvertRigidTransform_6bde60(void* result, const void* source);
}  // namespace nfs::camera
namespace nfs::math {
int TableAngle(float a, float b);
void ComposeTransform(void* result, const void* rows, const float* translation);
void NormaliseThree(float* result, const float* source);
}  // namespace nfs::math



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

// 0x00466A60, already ours: builds a transform out of a row block and a
// translation. Bare `ret`.
using ComposeFn = void(void*, const void*, const float*);

// 0x006BDE60: negates the translation, transposes the rotation and hands the
// pair to D3DXMatrixMultiply. Bare `ret`, answers its destination.
using InvertFn = void*(void*, const void*);

// 0x0045F490, already ours. Bare `ret`.
using NormaliseFn = void(float*, const float*);

// 0x0047B300: `ret 0x4` with the object in ecx, so thiscall. It reworks the
// three floats handed to it; the original always passes 0x008EE320.
using AdjustFn = void NFS_THISCALL(void*, float*);

}  // namespace

// 0x0047FE10. Keep the caller's own x87 operations and DWORD publication
// points ordered. External transforms and providers keep their existing ABI.
bool Sub_47fe10(void* subject, int /*unused by the original*/,
                const void* placement) {
    void* const view = NFS_OBJ(bss_00919650, .field_40);
    if (view == nullptr) {
        return false;
    }

    struct Frame {
        unsigned unused00[6];
        float nearScale;
        float sharedLengthAndFarScale;
        float origin[4];
        float nearPlace[4];
        unsigned unused40[9];
        unsigned debugWord;
        unsigned char debugTail;
        unsigned char padding69[3];
        float dotUpward;
        float toOther[4];
        float upward[4];
        float toTarget[4];
        float along[4];
        unsigned unusedB0[7];
        float spread;
    } frame;
    static_assert(__builtin_offsetof(Frame, nearScale) == 0x18);
    static_assert(__builtin_offsetof(Frame, sharedLengthAndFarScale) == 0x1c);
    static_assert(__builtin_offsetof(Frame, origin) == 0x20);
    static_assert(__builtin_offsetof(Frame, nearPlace) == 0x30);
    static_assert(__builtin_offsetof(Frame, debugWord) == 0x64);
    static_assert(__builtin_offsetof(Frame, debugTail) == 0x68);
    static_assert(__builtin_offsetof(Frame, dotUpward) == 0x6c);
    static_assert(__builtin_offsetof(Frame, toOther) == 0x70);
    static_assert(__builtin_offsetof(Frame, upward) == 0x80);
    static_assert(__builtin_offsetof(Frame, toTarget) == 0x90);
    static_assert(__builtin_offsetof(Frame, along) == 0xa0);
    static_assert(__builtin_offsetof(Frame, spread) == 0xcc);
    static_assert(sizeof(Frame) == 0xd0);

    // Preserve the original five-byte debug publication as raw bytes.
    asm volatile("movl " NFS_ASM_AT(rdata_008950C0, +0x4, 0x008950c4) ", %%eax\n\t"
                 "movb " NFS_ASM_AT(rdata_008950C0, +0x8, 0x008950c8) ", %%cl\n\t"
                 "movl %%eax, 100(%[frame])\n\t"
                 "movb %%cl, 104(%[frame])"
                 :
                 : [frame] "r"(&frame)
                 : "eax", "ecx", "memory");

    float composed[16];
    float inverted[16];
    ::nfs::ZeroWordsBlock(composed, 16u);
    ::nfs::ZeroWordsBlock(inverted, 16u);
    ::nfs::Named<ComposeFn>(&::nfs::math::ComposeTransform)(
        composed, static_cast<const char*>(placement) + 0x10,
        static_cast<const float*>(placement));
    ::nfs::Named<InvertFn>(&::nfs::camera::InvertRigidTransform_6bde60)(inverted, composed);

    float farPlace[4];
    ::nfs::ZeroWordsBlock(frame.nearPlace, 4u);
    ::nfs::ZeroWordsBlock(farPlace, 4u);
    ::nfs::Named<::nfs::math::eMulVector3Fn>(&::nfs::math::eMulVector3)(
        frame.nearPlace, inverted, &At<const float>(view, 0x40u));
    ::nfs::Named<::nfs::math::eMulVector3Fn>(&::nfs::math::eMulVector3)(
        farPlace, inverted, &At<const float>(view, 0x60u));
    asm volatile("flds 0(%[to])\n\t"
                 "fsubs 0(%[from])\n\t"
                 "movl $0, 12(%[out])\n\t"
                 "fstps 0(%[out])\n\t"
                 "flds 4(%[to])\n\t"
                 "fsubs 4(%[from])\n\t"
                 "fstps 4(%[out])\n\t"
                 "flds 8(%[to])\n\t"
                 "fsubs 8(%[from])\n\t"
                 "fstps 8(%[out])"
                 :
                 : [to] "r"(farPlace), [from] "r"(frame.nearPlace),
                   [out] "r"(frame.along)
                 : "memory", "st");
    ::nfs::Named<NormaliseFn>(&::nfs::math::NormaliseThree)(frame.along, frame.along);

    ::nfs::ZeroWordsBlock(frame.upward, 4u);
    ::nfs::Named<::nfs::math::eMulVector3Fn>(&::nfs::math::eMulVector3)(
        frame.upward, inverted, &At<const float>(view, 0x200u));
    ::nfs::Named<NormaliseFn>(&::nfs::math::NormaliseThree)(frame.upward, frame.upward);

    // Origin loads X/Y/Z. The next two source triples load Z/X/Y.
    // Each raw snapshot precedes the original optional Y sign flip/provider.
    asm volatile("movl 28(%[subject]), %%eax\n\t"
                 "movl 32(%[subject]), %%ecx\n\t"
                 "movl 36(%[subject]), %%edx\n\t"
                 "movl %%eax, 32(%[frame])\n\t"
                 "cmpb $0, " NFS_ASM_AT(cameraTrackDisplayState, +0x0, 0x009110a0) "\n\t"
                 "movl $0, 44(%[frame])\n\t"
                 "movl %%ecx, 36(%[frame])\n\t"
                 "movl %%edx, 40(%[frame])\n\t"
                 "je 1f\n\t"
                 "flds 36(%[frame])\n\t"
                 "fchs\n\t"
                 "fstps 36(%[frame])\n\t"
                 "1:"
                 :
                 : [subject] "r"(subject), [frame] "r"(&frame)
                 : "eax", "ecx", "edx", "cc", "memory", "st");
    if (At<const unsigned char>(subject, 4u) == 3) {
        ::nfs::Named<AdjustFn>(&::nfs::camera::SampleView_47b300)(
            reinterpret_cast<void*>(NFS_AT(iceManagerStorage)), frame.origin);
    }

    float target[4];
    asm volatile("movl 60(%[subject]), %%eax\n\t"
                 "movl 52(%[subject]), %%ecx\n\t"
                 "movl 56(%[subject]), %%edx\n\t"
                 "movl %%eax, 8(%[target])\n\t"
                 "cmpb $0, " NFS_ASM_AT(cameraTrackDisplayState, +0x0, 0x009110a0) "\n\t"
                 "movl %%ecx, 0(%[target])\n\t"
                 "movl %%edx, 4(%[target])\n\t"
                 "movl $0, 12(%[target])\n\t"
                 "je 1f\n\t"
                 "flds 4(%[target])\n\t"
                 "fchs\n\t"
                 "fstps 4(%[target])\n\t"
                 "1:"
                 :
                 : [subject] "r"(subject), [target] "r"(target)
                 : "eax", "ecx", "edx", "cc", "memory", "st");
    if (At<const unsigned char>(subject, 5u) == 3) {
        ::nfs::Named<AdjustFn>(&::nfs::camera::SampleView_47b300)(
            reinterpret_cast<void*>(NFS_AT(iceManagerStorage)), target);
    }
    asm volatile("flds 0(%[to])\n\t"
                 "fsubs 0(%[from])\n\t"
                 "fstps 0(%[out])\n\t"
                 "movl $0, 12(%[out])\n\t"
                 "flds 4(%[to])\n\t"
                 "fsubs 4(%[from])\n\t"
                 "fstps 4(%[out])\n\t"
                 "flds 8(%[to])\n\t"
                 "fsubs 8(%[from])\n\t"
                 "fstps 8(%[out])"
                 :
                 : [to] "r"(target), [from] "r"(frame.origin),
                   [out] "r"(frame.toTarget)
                 : "memory", "st");
    ::nfs::Named<NormaliseFn>(&::nfs::math::NormaliseThree)(frame.toTarget, frame.toTarget);

    float other[4];
    asm volatile("movl 48(%[subject]), %%eax\n\t"
                 "movl 40(%[subject]), %%ecx\n\t"
                 "movl 44(%[subject]), %%edx\n\t"
                 "movl %%eax, 8(%[other])\n\t"
                 "cmpb $0, " NFS_ASM_AT(cameraTrackDisplayState, +0x0, 0x009110a0) "\n\t"
                 "movl $0, 12(%[other])\n\t"
                 "movl $0, 12(%[out])\n\t"
                 "movl %%ecx, 0(%[other])\n\t"
                 "movl %%edx, 4(%[other])\n\t"
                 "je 1f\n\t"
                 "flds 4(%[other])\n\t"
                 "fchs\n\t"
                 "fstps 4(%[other])\n\t"
                 "1:"
                 :
                 : [subject] "r"(subject), [other] "r"(other),
                   [out] "r"(frame.toOther)
                 : "eax", "ecx", "edx", "cc", "memory", "st");
    if (At<const unsigned char>(subject, 4u) == 3) {
        ::nfs::Named<AdjustFn>(&::nfs::camera::SampleView_47b300)(
            reinterpret_cast<void*>(NFS_AT(iceManagerStorage)), other);
    }
    asm volatile("flds 0(%[to])\n\t"
                 "fsubs 0(%[from])\n\t"
                 "fstps 0(%[out])\n\t"
                 "flds 4(%[to])\n\t"
                 "fsubs 4(%[from])\n\t"
                 "fstps 4(%[out])\n\t"
                 "flds 8(%[to])\n\t"
                 "fsubs 8(%[from])\n\t"
                 "fstps 8(%[out])"
                 :
                 : [to] "r"(other), [from] "r"(frame.origin),
                   [out] "r"(frame.toOther)
                 : "memory", "st");
    ::nfs::Named<NormaliseFn>(&::nfs::math::NormaliseThree)(frame.toOther, frame.toOther);

    float unread[4];
    ::nfs::ZeroWordsBlock(unread, 4u);
    ::nfs::Named<::nfs::math::eMulVector3Fn>(&::nfs::math::eMulVector3)(
        unread, composed, frame.origin);

    // One ordered scope retains dotAlong and the second tangent on x87,
    // including every original status mask, raw argument and DWORD slot reuse.
    unsigned accepted;
    asm volatile(
                 "flds 164(%[frame])\n\t"
                 "fmuls 148(%[frame])\n\t"
                 "fcoms " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
                 "fnstsw %%ax\n\t"
                 "testb $0x1, %%ah\n\t"
                 "jne .Lview_480486%=\n\t"
                 "flds 160(%[frame])\n\t"
                 "movb $0x31, 100(%[frame])\n\t"
                 "fmuls 144(%[frame])\n\t"
                 "flds 168(%[frame])\n\t"
                 "fmuls 152(%[frame])\n\t"
                 "faddp %%st, %%st(1)\n\t"
                 "faddp %%st, %%st(1)\n\t"
                 "flds 120(%[frame])\n\t"
                 "fmuls 136(%[frame])\n\t"
                 "flds 116(%[frame])\n\t"
                 "fmuls 132(%[frame])\n\t"
                 "faddp %%st, %%st(1)\n\t"
                 "flds 112(%[frame])\n\t"
                 "fmuls 128(%[frame])\n\t"
                 "faddp %%st, %%st(1)\n\t"
                 "fstps 108(%[frame])\n\t"
                 "fcoms " NFS_ASM_AT(sharedFloatNegativeHalf, +0x0, 0x00891068) "\n\t"
                 "fnstsw %%ax\n\t"
                 "testb $0x41, %%ah\n\t"
                 "jne .Lview_480486%=\n\t"
                 "fcoms " NFS_ASM_AT(rdata_008950C0, +0x0, 0x008950c0) "\n\t"
                 "fnstsw %%ax\n\t"
                 "testb $0x5, %%ah\n\t"
                 "jp .Lview_480386%=\n\t"
                 "fcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
                 "fnstsw %%ax\n\t"
                 "testb $0x41, %%ah\n\t"
                 "jne .Lview_48047b%=\n\t"
                 "jmp .Lview_48046a%=\n\t"
                 ".Lview_480386%=:\n\t"
                 "movb $0x30, 101(%[frame])\n\t"
                 "fstp %%st(0)\n\t"
                 "movzwl 196(%%ebx), %%eax\n\t"
                 "shrw $1, %%ax\n\t"
                 "pushl %%eax\n\t"
                 "call " NFS_ASM_CODE(4625056) "\n\t"
                 "fstps 204(%[frame])\n\t"
                 "flds 56(%[frame])\n\t"
                 "movl 84(%%esi), %%ecx\n\t"
                 "fmuls 56(%[frame])\n\t"
                 "movl %%ecx, %%edx\n\t"
                 "flds 52(%[frame])\n\t"
                 "pushl $0x417f5c2a\n\t"
                 "fmuls 52(%[frame])\n\t"
                 "pushl %%edx\n\t"
                 "movl %%ecx, 24(%[frame])\n\t"
                 "faddp %%st, %%st(1)\n\t"
                 "flds 48(%[frame])\n\t"
                 "fmuls 48(%[frame])\n\t"
                 "faddp %%st, %%st(1)\n\t"
                 "fstps 28(%[frame])\n\t"
                 "call " NFS_ASM_CODE(4579024) "\n\t"
                 "andl $0x7fff, %%eax\n\t"
                 "pushl %%eax\n\t"
                 "call " NFS_ASM_CODE(4625056) "\n\t"
                 "flds 28(%[frame])\n\t"
                 "fsqrt\n\t"
                 "addl $0x10, %%esp\n\t"
                 "fmuls 204(%[frame])\n\t"
                 "fdivrs " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"
                 "fstps 24(%[frame])\n\t"
                 "flds 40(%[frame])\n\t"
                 "fmuls 40(%[frame])\n\t"
                 "flds 36(%[frame])\n\t"
                 "fmuls 36(%[frame])\n\t"
                 "faddp %%st, %%st(1)\n\t"
                 "flds 32(%[frame])\n\t"
                 "fmuls 32(%[frame])\n\t"
                 "faddp %%st, %%st(1)\n\t"
                 "fsqrt\n\t"
                 "fmul %%st(1), %%st\n\t"
                 "fdivrs " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"
                 "fstps 28(%[frame])\n\t"
                 "fstp %%st(0)\n\t"
                 "flds 24(%[frame])\n\t"
                 "fcomps 28(%[frame])\n\t"
                 "fnstsw %%ax\n\t"
                 "testb $0x41, %%ah\n\t"
                 "jne .Lview_48043e%=\n\t"
                 "flds 24(%[frame])\n\t"
                 "jmp .Lview_480442%=\n\t"
                 ".Lview_48043e%=:\n\t"
                 "flds 28(%[frame])\n\t"
                 ".Lview_480442%=:\n\t"
                 "flds 28(%[frame])\n\t"
                 "fsubs 24(%[frame])\n\t"
                 "fcoms " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
                 "fnstsw %%ax\n\t"
                 "testb $0x5, %%ah\n\t"
                 "jp .Lview_480459%=\n\t"
                 "fchs\n\t"
                 ".Lview_480459%=:\n\t"
                 "fdiv %%st(1), %%st\n\t"
                 "fcomps " NFS_ASM_AT(cameraCurveHalfRecord, +0x0, 0x00894594) "\n\t"
                 "fnstsw %%ax\n\t"
                 "fstp %%st(0)\n\t"
                 "testb $0x41, %%ah\n\t"
                 "jne .Lview_480488%=\n\t"
                 ".Lview_48046a%=:\n\t"
                 "flds 108(%[frame])\n\t"
                 "fcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
                 "fnstsw %%ax\n\t"
                 "testb $0x41, %%ah\n\t"
                 "jne .Lview_480488%=\n\t"
                 "jmp .Lview_48047b%=\n\t"
                 ".Lview_480486%=:\n\t"
                 "fstp %%st(0)\n\t"
                 ".Lview_480488%=:\n\t"
                 "xorl %%eax, %%eax\n\t"
                 "jmp .Lview_done%=\n\t"
                 ".Lview_48047b%=:\n\t"
                 "movl $1, %%eax\n\t"
                 ".Lview_done%=:\n\t"
                 : "=&a"(accepted)
                 : [frame] "D"(&frame), "S"(subject), "b"(view)
                 : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
                   "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return accepted != 0;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0047fe10, nfs::math::Sub_47fe10);
NFS_DIAGNOSTIC_CODE(0x0047fe10, nfs::math::Sub_47fe10);

#endif
