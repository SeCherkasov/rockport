#include "game/camera/movers/nis_camera_mover.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"


namespace nfs::camera {

int NISCameraMover::EvaluateIntegerCurveBorrowed(NISCameraMover* self,
                                                const volatile float& actualTime) {
    const auto* const record = static_cast<const volatile unsigned char*>(self->cut);
    if (record != nullptr && record[2] != 0) {
        return EvaluateCubicInteger(self, actualTime);
    }
    return EvaluateLinearInteger(self, actualTime);
}

int NISCameraMover::EvaluateIntegerCurve(const volatile float& actualTime) {
    return EvaluateIntegerCurveBorrowed(this, actualTime);
}

// Only the FP chain is kept together: every time read is F32 at its original
// home, coefficients are F32, and the unspilled ST0 goes straight to _ftol.
int NISCameraMover::EvaluateCubicInteger(NISCameraMover*, const volatile float&) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp, %%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "andl $-16, %%esp\n\t"
        "movl 8(%%ebp), %%eax\n\t"
        "movl 12(%%ebp), %%edx\n\t"
        "movl 0x90(%%eax), %%eax\n\t"
        "flds (%%edx)\n\t"
        "fmuls 0x10(%%eax)\n\t"
        "fadds 0x14(%%eax)\n\t"
        "fmuls (%%edx)\n\t"
        "fadds 0x18(%%eax)\n\t"
        "fmuls (%%edx)\n\t"
        "fadds 0x1c(%%eax)\n\t"
        "call %P[truncate]\n\t"
        "movl %%ebp, %%esp\n\tpopl %%ebp\n\t"
        ".cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [truncate] "i" (&::nfs::math::TruncateX87ToInt64)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
          "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

int NISCameraMover::EvaluateLinearInteger(NISCameraMover*, const volatile float&) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp, %%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "andl $-16, %%esp\n\t"
        "movl 8(%%ebp), %%eax\n\t"
        "movl 12(%%ebp), %%edx\n\t"
        "flds %[one]\n\t"
        "movl 0x90(%%eax), %%eax\n\t"
        "fsubs (%%edx)\n\t"
        "fmuls (%%eax)\n\t"
        "flds (%%edx)\n\t"
        "fmuls 8(%%eax)\n\t"
        "faddp %%st, %%st(1)\n\t"
        "call %P[truncate]\n\t"
        "movl %%ebp, %%esp\n\tpopl %%ebp\n\t"
        ".cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [truncate] "i" (&::nfs::math::TruncateX87ToInt64),
            [one] "m" (::nfs::copy::sharedUnitAndBaseInterface.unity)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
          "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

// The original stack word remains the source of every FP read; only its
// address enters the aligned ordinary C++ packet used to select the branch.
int NFS_THISCALL NISCameraMover::EvaluateIntegerCurveEntry(NISCameraMover*, float) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp, %%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "leal 8(%%ebp), %%edx\n\t"
        "andl $-16, %%esp\n\tsubl $8, %%esp\n\t"
        "pushl %%edx\n\tpushl %%ecx\n\t"
        "call %P[operation]\n\t"
        "movl %%ebp, %%esp\n\tpopl %%ebp\n\t"
        ".cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret $4"
        : : [operation] "i" (&NISCameraMover::EvaluateIntegerCurveBorrowed)
        : "eax", "ecx", "edx", "cc", "memory");
}
}  // namespace nfs::camera

NFS_BIND_CODE(0x0046DEE0, nfs::camera::NISCameraMover::EvaluateIntegerCurveEntry);
NFS_DIAGNOSTIC_CODE(0x0046DEE0, nfs::camera::NISCameraMover::EvaluateIntegerCurveEntry);
