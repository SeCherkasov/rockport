#if defined(__i386__)
#include "core/original_data/shared/angular_and_sample_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/camera/controllers/camera_parameter_curve.h"

#include "core/hook.h"
#include "game/math/scalar/sine.h"
#include "game/memory/runtime_memory.h"
#include "game/memory/release_transport.h"
#include "game/memory/scalar_deleting_entry.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::camera {
namespace {


__attribute__((naked, noipa))
CameraParameterCurve* NFS_THISCALL DeleteCameraParameterCurveBase(CameraParameterCurve*, unsigned) {
    NFS_DELETE_AFTER_BASE_DISPATCH(NFS_AT(rdata_00894AC8, 4), &memory::runtime::ReleaseUnspecified);
}

void InitializeRanges(CameraParameterCurve& base, CameraParameterRange& output,
                      const CameraCurveArguments& incoming, unsigned table) {
    // 468EE0/468F50: the original arguments can alias the destination. Keep
    // high-before-low capture and each later read between the native stores.
    const unsigned high = incoming.inputHigh;
    const unsigned low = incoming.inputLow;
    base.input.lowBits = low;
    const unsigned outputLow = incoming.outputLow;
    base.input.highBits = high;
    const unsigned outputHigh = incoming.outputHigh;
    base.table = table;
    output.lowBits = outputLow;
    output.highBits = outputHigh;
}

}  // namespace

CameraParameterCurve* CameraParameterCurve::Initialize(
    const CameraCurveArguments& incoming) {
    const unsigned high = incoming.inputHigh;
    const unsigned low = incoming.inputLow;
    table = NFS_AT(rdata_00894AC8, 4);
    input.lowBits = low;
    input.highBits = high;
    return this;
}

void CameraParameterCurve::Destroy() { table = NFS_AT(rdata_00894AC8, 4); }

SineCameraParameterCurve* SineCameraParameterCurve::Initialize(
    const CameraCurveArguments& incoming) {
    InitializeRanges(base, output, incoming, NFS_AT(rdata_00894AC8, 0xc));
    return this;
}
void SineCameraParameterCurve::Destroy() { base.Destroy(); }
SineCameraParameterCurve* SineCameraParameterCurve::Delete(
    const volatile unsigned& actualFlags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&actualFlags) & 1) != 0)
        memory::runtime::Release(this);
    return this;
}

LinearCameraParameterCurve* LinearCameraParameterCurve::Initialize(
    const CameraCurveArguments& incoming) {
    InitializeRanges(base, output, incoming, NFS_AT(rdata_00894AC8, 0x14));
    return this;
}
void LinearCameraParameterCurve::Destroy() { base.Destroy(); }
LinearCameraParameterCurve* LinearCameraParameterCurve::Delete(
    const volatile unsigned& actualFlags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&actualFlags) & 1) != 0)
        memory::runtime::Release(this);
    return this;
}

// 468EC0..468ED3: the table is captured between FLD high and FSUB low.
// The sole F32 rounding overwrites the original packet before the tail jump;
// slot +4 therefore receives that very cell, with its original return address.
long double NFS_THISCALL __attribute__((naked, noipa))
CameraParameterCurve::EvaluateMappedFraction(CameraParameterCurve*, float) {
    asm volatile("flds 8(%%ecx)\n\t"
                 "movl (%%ecx),%%eax\n\t"
                 "fsubs 4(%%ecx)\n\t"
                 "fmuls 4(%%esp)\n\t"
                 "fadds 4(%%ecx)\n\t"
                 "fstps 4(%%esp)\n\t"
                 "jmp *4(%%eax)" : : : "memory");
}

// The sine provider returns wide ST0. Subtract -1 while its argument remains
// pending, then remove exactly one word; no intermediate float store is added.
long double NFS_THISCALL __attribute__((naked, noipa))
SineCameraParameterCurve::Evaluate(SineCameraParameterCurve*, float) {
    asm volatile("movl 4(%%esp),%%eax\n\t"
                 "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "movl %%ecx,%%esi\n\t"
                 "call %c[sine]\n\t"
                 "fsubs %c[negativeOne]\n\t"
                 "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "fmuls %c[half]\n\t"
                 "flds 16(%%esi)\n\t"
                 "fsubs 12(%%esi)\n\t"
                 "fmulp %%st,%%st(1)\n\t"
                 "fadds 12(%%esi)\n\t"
                 "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
                 "ret $4"
                 : : [sine] "i"(&math::SineOfRadians),
                     [negativeOne] "i"(NFS_AT(earlySharedFloatNegativeOne)),
                     [half] "i"(NFS_AT(cameraCurveHalfRecord)) : "memory");
}

long double NFS_THISCALL __attribute__((naked, noipa))
LinearCameraParameterCurve::Evaluate(LinearCameraParameterCurve*, float) {
    asm volatile("flds 16(%%ecx)\n\t"
                 "fsubs 12(%%ecx)\n\t"
                 "fmuls 4(%%esp)\n\t"
                 "fadds 12(%%ecx)\n\t"
                 "ret $4" : : : "memory");
}

namespace {
CameraParameterCurve* __attribute__((noipa)) ConstructBase(
    CameraParameterCurve* self, const CameraCurveArguments* incoming) {
    return self->Initialize(*incoming);
}
SineCameraParameterCurve* __attribute__((noipa)) ConstructSine(
    SineCameraParameterCurve* self, const CameraCurveArguments* incoming) {
    return self->Initialize(*incoming);
}
LinearCameraParameterCurve* __attribute__((noipa)) ConstructLinear(
    LinearCameraParameterCurve* self, const CameraCurveArguments* incoming) {
    return self->Initialize(*incoming);
}
SineCameraParameterCurve* DeleteSine(
    SineCameraParameterCurve* self, const volatile unsigned* flags) {
    return self->Delete(*flags);
}
LinearCameraParameterCurve* DeleteLinear(
    LinearCameraParameterCurve* self, const volatile unsigned* flags) {
    return self->Delete(*flags);
}
}  // namespace

// Only the bridge transports arguments. Typed methods above own range writes.
#define CURVE_CTOR_FRONT(name, target, words) \
    void* NFS_THISCALL __attribute__((naked, noipa)) name(void*, unsigned, unsigned, \
                                                        unsigned, unsigned) { \
        asm volatile("leal 4(%%esp),%%eax\n\t" \
                     "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
                     "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t" \
                     "call %P[body]\n\t" \
                     "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t" \
                     "ret $" #words : : [body] "i"(&target) : "memory"); \
    }
CURVE_CTOR_FRONT(ConstructSineCurve_468ee0, ConstructSine, 16)
CURVE_CTOR_FRONT(ConstructLinearCurve_468f50, ConstructLinear, 16)
#undef CURVE_CTOR_FRONT

void* NFS_THISCALL __attribute__((naked, noipa))
ConstructParameterCurve_468e90(void*, unsigned, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[body]\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $8" : : [body] "i"(&ConstructBase) : "memory");
}

#define CURVE_DELETE_FRONT(name, target) \
    void* NFS_THISCALL __attribute__((naked, noipa)) name(void*, unsigned) { \
        asm volatile("leal 4(%%esp),%%eax\n\t" \
                     "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
                     "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t" \
                     "call %P[body]\n\t" \
                     "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t" \
                     "ret $4" : : [body] "i"(&target) : "memory"); \
    }
CURVE_DELETE_FRONT(DeleteSineCurve_471330, DeleteSine)
CURVE_DELETE_FRONT(DeleteLinearCurve_471350, DeleteLinear)
#undef CURVE_DELETE_FRONT
}  // namespace nfs::camera

NFS_BIND_CODE(0x00468e90, nfs::camera::ConstructParameterCurve_468e90);
NFS_DIAGNOSTIC_CODE(0x00468e90, nfs::camera::ConstructParameterCurve_468e90);
NFS_BIND_CODE(0x00468ec0, nfs::camera::CameraParameterCurve::EvaluateMappedFraction);
NFS_DIAGNOSTIC_CODE(0x00468ec0, nfs::camera::CameraParameterCurve::EvaluateMappedFraction);
NFS_BIND_CODE(0x00468ee0, nfs::camera::ConstructSineCurve_468ee0);
NFS_DIAGNOSTIC_CODE(0x00468ee0, nfs::camera::ConstructSineCurve_468ee0);
NFS_BIND_CODE(0x00468f20, nfs::camera::SineCameraParameterCurve::Evaluate);
NFS_DIAGNOSTIC_CODE(0x00468f20, nfs::camera::SineCameraParameterCurve::Evaluate);
NFS_BIND_CODE(0x00468f50, nfs::camera::ConstructLinearCurve_468f50);
NFS_DIAGNOSTIC_CODE(0x00468f50, nfs::camera::ConstructLinearCurve_468f50);
NFS_BIND_CODE(0x00468f90, nfs::camera::LinearCameraParameterCurve::Evaluate);
NFS_DIAGNOSTIC_CODE(0x00468f90, nfs::camera::LinearCameraParameterCurve::Evaluate);
NFS_BIND_CODE(0x00471330, nfs::camera::DeleteSineCurve_471330);
NFS_DIAGNOSTIC_CODE(0x00471330, nfs::camera::DeleteSineCurve_471330);
NFS_BIND_CODE(0x00471350, nfs::camera::DeleteLinearCurve_471350);
NFS_DIAGNOSTIC_CODE(0x00471350, nfs::camera::DeleteLinearCurve_471350);
NFS_BIND_CODE(0x00471310, nfs::camera::DeleteCameraParameterCurveBase);
NFS_DIAGNOSTIC_CODE(0x00471310, nfs::camera::DeleteCameraParameterCurveBase);
#else
#include "game/camera/controllers/camera_parameter_curve.h"
#include "game/math/scalar/sine.h"
#include "game/math/precision_arithmetic.h"
#include "game/memory/runtime_memory.h"
#include <bit>
#include <cstdlib>

namespace nfs::camera {
namespace {
float Value(volatile unsigned& word) { return std::bit_cast<float>(unsigned(word)); }
math::Calculation EvaluateBase(CameraParameterCurve*, const volatile float&) { std::abort(); }
math::Calculation EvaluateSine(CameraParameterCurve* self, const volatile float& value) {
    return SineCameraParameterCurve::Evaluate(reinterpret_cast<SineCameraParameterCurve*>(self), value);
}
math::Calculation EvaluateLinear(CameraParameterCurve* self, const volatile float& value) {
    return LinearCameraParameterCurve::Evaluate(reinterpret_cast<LinearCameraParameterCurve*>(self), value);
}
const CameraParameterCurveTable BaseTable{EvaluateBase};
const CameraParameterCurveTable SineTable{EvaluateSine};
const CameraParameterCurveTable LinearTable{EvaluateLinear};
void InitializeRanges(CameraParameterCurve& base, CameraParameterRange& output,
                      const CameraCurveArguments& incoming,
                      const CameraParameterCurveTable* table) {
    const unsigned high = incoming.inputHigh;
    const unsigned low = incoming.inputLow;
    base.input.lowBits = low;
    const unsigned outputLow = incoming.outputLow;
    base.input.highBits = high;
    const unsigned outputHigh = incoming.outputHigh;
    base.table = table;
    output.lowBits = outputLow;
    output.highBits = outputHigh;
}
}
CameraParameterCurve* CameraParameterCurve::Initialize(const CameraCurveArguments& incoming) {
    const unsigned high = incoming.inputHigh;
    const unsigned low = incoming.inputLow;
    table = &BaseTable;
    input.lowBits = low;
    input.highBits = high;
    return this;
}
void CameraParameterCurve::Destroy() { table = &BaseTable; }
SineCameraParameterCurve* SineCameraParameterCurve::Initialize(const CameraCurveArguments& incoming) {
    InitializeRanges(base, output, incoming, &SineTable); return this;
}
LinearCameraParameterCurve* LinearCameraParameterCurve::Initialize(const CameraCurveArguments& incoming) {
    InitializeRanges(base, output, incoming, &LinearTable); return this;
}
void SineCameraParameterCurve::Destroy() { base.Destroy(); }
void LinearCameraParameterCurve::Destroy() { base.Destroy(); }
math::Calculation CameraParameterCurve::EvaluateMappedArgument(volatile float& fraction) {
    const float high = Value(input.highBits);
    const CameraParameterCurveTable* const heldTable = table;
    math::WithPrecision([&]<class Real>() {
        fraction = static_cast<float>((Real(high) - Value(input.lowBits)) * fraction + Value(input.lowBits));
    });
    return heldTable->evaluate(this, fraction);
}
math::Calculation NFS_THISCALL CameraParameterCurve::EvaluateMappedFraction(CameraParameterCurve* self, float fraction) {
    return self->EvaluateMappedArgument(fraction);
}
math::Calculation NFS_THISCALL SineCameraParameterCurve::Evaluate(SineCameraParameterCurve* self, float radians) {
    const math::Calculation sine = math::SineOfRadians(radians);
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        const auto raised = math::RoundCalculation<Real>(sine - math::Calculation(-1));
        const auto fraction = math::RoundCalculation<Real>(raised * math::Calculation(0.5));
        const Real span = Real(Value(self->output.highBits)) - Value(self->output.lowBits);
        const auto scaled = math::RoundCalculation<Real>(fraction * span);
        return math::RoundCalculation<Real>(scaled + Value(self->output.lowBits));
    });
}
math::Calculation NFS_THISCALL LinearCameraParameterCurve::Evaluate(LinearCameraParameterCurve* self, float fraction) {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        return (Real(Value(self->output.highBits)) - Value(self->output.lowBits)) * fraction + Value(self->output.lowBits);
    });
}
}
#endif
