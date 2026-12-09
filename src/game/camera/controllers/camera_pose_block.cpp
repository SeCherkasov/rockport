#include "game/camera/controllers/camera_pose_block.h"
#include "core/hook.h"
#include "game/math/calculation.h"

namespace nfs::math {
float* MultiplyAdd3IntoFirst(float*, const float*, const float*, float);
}
namespace nfs::camera {

float CameraPoseBlock::BlendPrimaryRow(const CameraPoseBlock& from,
                                        const CameraPoseBlock& onto,
                                        const volatile float& amount) {
    return math::WithPrecision([&]<class Real>() {
    const Real wideComplement = Real(1) - amount;
    // Native FST, without a pop: Y uses the wide complement while every
    // other component and the vector callbacks use its rounded F32 slot.
    const volatile float roundedComplement = static_cast<float>(wideComplement);
    const float complement = roundedComplement;
    const Real y = wideComplement * onto.primaryRow[1] +
        static_cast<Real>(amount) * from.primaryRow[1];
    const Real z = static_cast<Real>(complement) * onto.primaryRow[2] +
        static_cast<Real>(amount) * from.primaryRow[2];
    const volatile float w = static_cast<float>(
        static_cast<Real>(complement) * onto.primaryRow[3] +
        static_cast<Real>(amount) * from.primaryRow[3]);
    const Real x = static_cast<Real>(amount) * from.primaryRow[0] +
        static_cast<Real>(complement) * onto.primaryRow[0];

    // All input components have been read before the first output store.
    // Preserve W/X/Y/Z publication before rereading the borrowed amount.
    primaryRow[3] = w;
    asm volatile("" : : : "memory");
    primaryRow[0] = static_cast<float>(x);
    asm volatile("" : : : "memory");
    primaryRow[1] = static_cast<float>(y);
    asm volatile("" : : : "memory");
    primaryRow[2] = static_cast<float>(z);
    asm volatile("" : : : "memory");
    return complement;
    });
}

void CameraPoseBlock::CaptureScaledVectors(ScaledVectors& scaled,
                                           const CameraPoseBlock& from,
                                           const volatile float& amount) {
    // Capture all thirty products before the first callback. Output can
    // overlap either source block, so a row-at-a-time blend is different.
    math::WithPrecision([&]<class Real>() {
    for (unsigned row = 0; row != 10; ++row) {
        for (unsigned axis = 0; axis != 3; ++axis) {
            scaled[row][axis] = static_cast<float>(
                static_cast<Real>(amount) * from.vectors[row].xyz[axis]);
        }
    }
    });
}

float* CameraPoseBlock::BlendVectors(const ScaledVectors& scaled,
                                   const CameraPoseBlock& onto,
                                   float complement) {
    float* reply = nullptr;
    for (unsigned row = 0; row != 10; ++row) {
        reply = ::nfs::math::MultiplyAdd3IntoFirst(vectors[row].xyz, scaled[row],
                                                  onto.vectors[row].xyz, complement);
    }
    return reply;
}

float* CameraPoseBlock::BlendFrom(const CameraPoseBlock& from,
                                const CameraPoseBlock& onto,
                                const volatile float& amount) {
    const float complement = BlendPrimaryRow(from, onto, amount);
    ScaledVectors scaled;
    CaptureScaledVectors(scaled, from, amount);
    return BlendVectors(scaled, onto, complement);
}

namespace {
#if defined(__i386__)
struct __attribute__((may_alias)) PoseBlendIncoming {
    CameraPoseBlock* output;
    const CameraPoseBlock* from;
    const CameraPoseBlock* onto;
    volatile float amount;
};
static_assert(sizeof(PoseBlendIncoming) == 16);
static_assert(offsetof(PoseBlendIncoming, amount) == 12);

__attribute__((noinline, noipa)) float* BlendIncoming(PoseBlendIncoming* incoming) {
    // Native holds these three pointers throughout the vector callbacks;
    // only the amount remains a borrowed memory cell after publication.
    auto* const output = incoming->output;
    const auto* const from = incoming->from;
    const auto* const onto = incoming->onto;
    return output->BlendFrom(*from, *onto, incoming->amount);
}
#endif
}

#if defined(__i386__)
__attribute__((naked, noinline, noipa))
float* NFS_THISCALL BlendCameraPoseBlock(void*, CameraPoseBlock*,
                                     const CameraPoseBlock*,
                                     const CameraPoseBlock*, float) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tcall %c[body]\n\taddl $4,%%esp\n\t"
        "popl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret $16"
        : : [body] "i"(&BlendIncoming) : "memory");
    __builtin_unreachable();
}
#else
float* BlendCameraPoseBlock(void*, CameraPoseBlock* output,
    const CameraPoseBlock* from, const CameraPoseBlock* onto, float amount) {
    return output->BlendFrom(*from, *onto, amount);
}
#endif
} // namespace nfs::camera
#if defined(__i386__)
NFS_BIND_CODE(0x0046ab60, nfs::camera::BlendCameraPoseBlock);
NFS_DIAGNOSTIC_CODE(0x0046ab60, nfs::camera::BlendCameraPoseBlock);
#endif
