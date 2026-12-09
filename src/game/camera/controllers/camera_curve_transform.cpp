#include "game/camera/controllers/camera_curve_transform.h"
#include "core/hook.h"
#if defined(__i386__)
#include "core/original_data/shared/objects.h"
#else
#include "game/math/precision_arithmetic.h"
#endif

namespace nfs::math {
void* eMulVector(void* result, const void* matrix, const void* vector);
}

namespace nfs::camera {
namespace {
#if defined(__i386__)
__attribute__((noipa)) void EvaluateIncoming(CameraCurveTransform* owner,
                                            CameraCurveTransformArguments* incoming) {
    owner->Evaluate(*incoming);
}
#endif
} // namespace

CameraCurveTransform* CameraCurveTransform::InitializeBasis() {
    controlMatrix = nullptr;
    // Raw stores preserve the native matrix and leave +04..+0C untouched.
    basis[0] = 0x3f800000u;
    basis[1] = 0xc0400000u;
    basis[2] = 0x40400000u;
    basis[3] = 0xbf800000u;
    basis[4] = 0;
    basis[5] = 0x40400000u;
    basis[6] = 0xc0c00000u;
    basis[7] = 0x40400000u;
    basis[8] = 0;
    basis[9] = 0;
    basis[10] = 0x40400000u;
    basis[11] = 0xc0400000u;
    basis[12] = 0;
    basis[13] = 0;
    basis[14] = 0;
    basis[15] = 0x3f800000u;
    return this;
}

void CameraCurveTransform::BuildComplementWeights(
    const volatile float& parameter, float* weights) {
#if defined(__i386__)
    const auto& one = *reinterpret_cast<const volatile float*>(NFS_AT(sharedUnitAndBaseInterface));
    // Native keeps wide w=1-t after FST w32. Square is w32*wide-w,
    // rounded once; cube is wide-w*square32, rounded once. Computing all
    // three from a C++ float w would change the original rounding points.
    asm volatile(
        "flds %[one]\n\tfsubs %[parameter]\n\tfsts 8(%[weights])\n\t"
        "flds 8(%[weights])\n\tfmul %%st(1),%%st\n\t"
        "movl $0x3f800000,12(%[weights])\n\tfstps 4(%[weights])\n\t"
        "fmuls 4(%[weights])\n\tfstps 0(%[weights])"
        : : [one] "m" (one), [parameter] "m" (parameter),
            [weights] "r" (weights)
        : "st", "st(1)", "memory");
#else
    math::WithPrecision([&]<class Real>() {
        const auto complement = math::RoundCalculation<Real>(1.0 - math::Calculation(parameter));
        weights[2] = math::StoreCalculation32(complement);
        weights[3] = 1.0f;
        weights[1] = math::StoreCalculation32(math::RoundCalculation<Real>(math::Calculation(weights[2]) * complement));
        weights[0] = math::StoreCalculation32(math::RoundCalculation<Real>(complement * math::Calculation(weights[1])));
    });
#endif
}

void CameraCurveTransform::Evaluate(CameraCurveTransformArguments& incoming) {
    // A disabled channel does not read either original incoming cell.
    if (controlMatrix == nullptr) return;
    alignas(16) float weights[4];
    alignas(16) float blended[4];
    BuildComplementWeights(incoming.parameter, weights);
    math::eMulVector(blended, const_cast<const unsigned*>(basis), weights);

    // The first transform may change the owner or the caller's actual output
    // formal. Native captures the new control matrix first, then that cell.
    void* const matrix = controlMatrix;
    void* const output = incoming.output;
    math::eMulVector(output, matrix, blended);
}

CameraCurveTransform* NFS_THISCALL InitializeCameraCurveTransform(
    CameraCurveTransform* owner) {
    return owner->InitializeBasis();
}

// Native thiscall2/RET8. Borrow output and parameter directly from the
// original frame; in particular output remains live across the first call.
#if defined(__i386__)
__attribute__((naked, noipa)) void NFS_THISCALL EvaluateCameraCurveTransform(
    CameraCurveTransform*, void*, float) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset %%ebp,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %P[body]\n\taddl $8,%%esp\n\tpopl %%ebp\n\t"
        ".cfi_restore %%ebp\n\t.cfi_def_cfa %%esp,4\n\tret $8"
        : : [body] "i" (&EvaluateIncoming) : "memory");
}
#else
void EvaluateCameraCurveTransform(CameraCurveTransform* self, void* output, float parameter) {
    CameraCurveTransformArguments incoming{output, parameter};
    self->Evaluate(incoming);
}
#endif
} // namespace nfs::camera

NFS_BIND_CODE(0x0046b650, nfs::camera::InitializeCameraCurveTransform);
NFS_DIAGNOSTIC_CODE(0x0046b650, nfs::camera::InitializeCameraCurveTransform);
NFS_BIND_CODE(0x0046b6b0, nfs::camera::EvaluateCameraCurveTransform);
NFS_DIAGNOSTIC_CODE(0x0046b6b0, nfs::camera::EvaluateCameraCurveTransform);
