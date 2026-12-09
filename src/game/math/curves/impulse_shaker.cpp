#include "game/math/curves/curve_operands.h"
#if defined(__x86_64__)
#define NFS_CURVE_REAL Real
#else
#define NFS_CURVE_REAL ::nfs::math::Calculation
#endif
#include "game/math/calculation.h"
#include <cstdint>
#include "game/math/calculation.h"
#if !defined(__x86_64__)
#include "core/original_data/shared/early_shared_scalar_operands.h"
#endif
#include "game/math/curves/impulse_shaker.h"
#include "game/math/curves/shaker_presets.h"
#if defined(__i386__)
#include "game/math/scalar/integer_conversion_x87.h"
#endif
#include "game/math/scalar/integer_conversion.h"
#if !defined(__x86_64__)
#include "core/hook.h"
#endif
#if !defined(__x86_64__)
#include "game/camera/original_data/objects.h"
#endif
#if !defined(__x86_64__)
#include "core/original_data/shared/objects.h"
#endif

namespace nfs::file { int NFS_THISCALL IndexForKey_64bc80(void*, float); }
namespace nfs::math {
constinit const float kImpactShakeScale[3]{0.7f, 0.7f, 1.0f};

namespace {
// Each consecutive float pair is a knot's time and value.
constinit float shakerKnots[]{
    0.0f, 255.0f, 0.05f, 200.0f, 0.07f, 80.0f, 0.8f, 0.0f,
    0.0f, 255.0f, 0.15f, 255.0f, 0.2f, 120.0f, 1.2f, 0.0f,
    0.0f, 55.0f, 0.05f, 15.0f, 0.1f, 0.0f,
    0.0f, 80.0f, 0.05f, 15.0f, 0.1f, 0.0f,
    0.0f, 80.0f, 0.05f, 15.0f, 0.1f, 0.0f,
    0.0f, 255.0f, 0.15f, 255.0f,
    0.0f, 140.0f, 0.07f, 0.0f,
    0.0f, 255.0f, 0.05f, 0.0f, 0.07f, 255.0f, 0.15f, 0.0f,
    0.0f, 1.0f, 0.1f, 0.7f, 0.3f, 0.5f, 0.5f, 0.4f, 1.0f, 0.0f,
    0.0f, 255.0f, 0.075f, 20.0f, 0.2f, 0.0f,
    0.0f, 45.0f, 0.25f, 35.0f,
    0.0f, 45.0f, 0.01f, 1.0f,
    0.0f, 70.0f, 1.0f, 1.0f,
    0.0f, 45.0f, 0.01f, 0.0f,
    0.0f, 55.0f, 0.01f, 15.0f, 0.05f, 0.0f,
};

constinit tEnvelope shakerPresets[]{
    {shakerKnots + 0, 4},
    {shakerKnots + 8, 4},
    {shakerKnots + 16, 3},
    {shakerKnots + 22, 3},
    {shakerKnots + 28, 3},
    {shakerKnots + 34, 2},
    {shakerKnots + 38, 2},
    {shakerKnots + 42, 4},
    {shakerKnots + 50, 5},
    {shakerKnots + 60, 3},
    {shakerKnots + 66, 2},
    {shakerKnots + 70, 2},
    {shakerKnots + 74, 2},
    {shakerKnots + 78, 2},
    {shakerKnots + 82, 3},
};
static_assert(sizeof(tEnvelope) == 2 * sizeof(void*));
constexpr unsigned kDefaultShakerPreset = 8;
}  // namespace

tEnvelope* DefaultShakerEnvelope() {
    return &shakerPresets[kDefaultShakerPreset];
}

#if defined(__x86_64__)
Calculation tEnvelope::Evaluate(const volatile float& actualValue) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> Calculation {
#endif

    const float value = actualValue;
    const float* const knots = field_0;
    if (value < knots[0]) return ::nfs::math::CurveOperands::Zero();
    const int count = field_4;
    if (value >= knots[(count - 1) * 2]) return ::nfs::math::CurveOperands::Zero();
    int span = 0;
    while (span < count && !(actualValue < knots[span * 2])) ++span;
    if (span > 0) --span;
    NFS_CURVE_REAL slope = ::nfs::math::CurveOperands::Zero();
    if (span >= 0 && span <= count - 2)
        slope = (static_cast<NFS_CURVE_REAL>(knots[span * 2 + 3]) - knots[span * 2 + 1]) /
                (static_cast<NFS_CURVE_REAL>(knots[span * 2 + 2]) - knots[span * 2]);
    return slope * (static_cast<NFS_CURVE_REAL>(actualValue) - knots[span * 2]) + knots[span * 2 + 1];

#if defined(__x86_64__)
    });
#endif
}
unsigned long long tShaker::Sample(float* volatile& actualOutput) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> unsigned long long {
#endif

    const NFS_CURVE_REAL gate = static_cast<NFS_CURVE_REAL>(__builtin_bit_cast(float, static_cast<unsigned>(gateScaleBits))) * phase;
    NFS_CURVE_REAL factor = ::nfs::math::CurveOperands::Zero();
    if ((IntegerConversion::ToInt32(gate) & 1) == 0) {
        tEnvelope* const active = envelope;
        if (active) { volatile float position = phase; factor = active->Evaluate(position); }
    }
    const float y = direction[1];
    const unsigned z = __builtin_bit_cast(unsigned, static_cast<float>(direction[2]));
    float* const output = actualOutput;
    output[0] = static_cast<float>(factor * direction[0]);
    output[1] = static_cast<float>(static_cast<NFS_CURVE_REAL>(y) * factor);
    output[2] = static_cast<float>(static_cast<NFS_CURVE_REAL>(__builtin_bit_cast(float, z)) * factor);
    return (static_cast<unsigned long long>(z) << 32) |
        static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(output));

#if defined(__x86_64__)
    });
#endif
}
unsigned long long tShaker::Arm(ShakerArmArguments& actual) {
    const float* const source = actual.direction;
    const float y = source[1];
    const unsigned gate = actual.gateScaleBits;
    const float z = source[2];
    const float x = source[0];
    const unsigned period = actual.periodBits;
    envelope = DefaultShakerEnvelope();
    phase = 0.0f;
    periodBits = period;
    direction[0] = x * ::nfs::math::CurveOperands::NegativeOne();
    gateScaleBits = gate;
    direction[1] = y * ::nfs::math::CurveOperands::NegativeOne();
    direction[2] = z * ::nfs::math::CurveOperands::NegativeOne();
    return (static_cast<unsigned long long>(gate) << 32) | period;
}
Calculation NFS_THISCALL tEnvelope_GetValue(void* self, float value) {
    volatile float actual = value;
    return static_cast<tEnvelope*>(self)->Evaluate(actual);
}
float* NFS_THISCALL tShaker_GetValue(void* self, float* output) {
    float* volatile actual = output;
    static_cast<tShaker*>(self)->Sample(actual);
    return output;
}
void NFS_THISCALL StoreNegatedTriple(void* self, const float* direction,
                                    unsigned periodBits, unsigned gateScaleBits) {
    ShakerArmArguments actual{direction, periodBits, gateScaleBits};
    static_cast<tShaker*>(self)->Arm(actual);
}
#else
namespace {
static_assert(sizeof(::nfs::math::Calculation) == 12 && alignof(::nfs::math::Calculation) == 4);
struct EnvelopeInterval {
    const float* knots;
    int count;
};
::nfs::math::Calculation ZeroEnvelopeValue() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero));
}
// 64BDF0..BE1E: read the value before the held knot pointer. Read count only
// after the lower test passes; the upper test also admits unordered values.
__attribute__((naked, noipa))
unsigned CaptureActiveInterval(tEnvelope*, const volatile float*, EnvelopeInterval*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ebp\n\t"
        ".cfi_def_cfa_offset 8\n\t"
        ".cfi_offset 5,-8\n\t"
        "mov ebp,esp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "push ebx\n\t"
        ".cfi_offset 3,-12\n\t"
        "push esi\n\t"
        ".cfi_offset 6,-16\n\t"
        "push edi\n\t"
        ".cfi_offset 7,-20\n\t"
        "and esp,-16\n\t"
        "mov ebx,DWORD PTR [ebp+8]\n\t"
        "mov edx,DWORD PTR [ebp+12]\n\t"
        "mov ecx,DWORD PTR [ebp+16]\n\t"
        "fld DWORD PTR [edx]\n\t"
        "mov esi,DWORD PTR [ebx]\n\t"
        "fcomp DWORD PTR [esi]\n\t"
        "fnstsw ax\n\t"
        "test ah,5\n\t"
        "jnp 1f\n\t"
        "mov edi,DWORD PTR [ebx+4]\n\t"
        "fld DWORD PTR [edx]\n\t"
        "fcomp DWORD PTR [esi+edi*8-8]\n\t"
        "fnstsw ax\n\t"
        "test ah,1\n\t"
        "jz 1f\n\t"
        "mov DWORD PTR [ecx],esi\n\t"
        "mov DWORD PTR [ecx+4],edi\n\t"
        "mov eax,1\n\t"
        "jmp 2f\n\t"
        "1:\n\t"
        "xor eax,eax\n\t"
        "2:\n\t"
        "lea esp,[ebp-12]\n\t"
        "pop edi\n\t"
        ".cfi_restore 7\n\t"
        "pop esi\n\t"
        ".cfi_restore 6\n\t"
        "pop ebx\n\t"
        ".cfi_restore 3\n\t"
        "mov esp,ebp\n\t"
        "pop ebp\n\t"
        ".cfi_restore 5\n\t"
        ".cfi_def_cfa 4,4\n\t"
        "ret\n\t"
        ".att_syntax prefix\n\t");
}

// 64BE1E..28: the search receives a raw copy, not a numeric float conversion.
__attribute__((naked, noipa))
int FindEnvelopeSpan(tEnvelope*, const volatile float*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ebp\n\t"
        ".cfi_def_cfa_offset 8\n\t"
        ".cfi_offset 5,-8\n\t"
        "mov ebp,esp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "push ebx\n\t"
        ".cfi_offset 3,-12\n\t"
        "push esi\n\t"
        ".cfi_offset 6,-16\n\t"
        "push edi\n\t"
        ".cfi_offset 7,-20\n\t"
        "and esp,-16\n\t"
        "mov ecx,DWORD PTR [ebp+8]\n\t"
        "mov edx,DWORD PTR [ebp+12]\n\t"
        "push DWORD PTR [edx]\n\t"
        "call %P[search]\n\t"
        "lea esp,[ebp-12]\n\t"
        "pop edi\n\t"
        ".cfi_restore 7\n\t"
        "pop esi\n\t"
        ".cfi_restore 6\n\t"
        "pop ebx\n\t"
        ".cfi_restore 3\n\t"
        "mov esp,ebp\n\t"
        "pop ebp\n\t"
        ".cfi_restore 5\n\t"
        ".cfi_def_cfa 4,4\n\t"
        "ret\n\t"
        ".att_syntax prefix\n\t"
        : : [search] "i"(&::nfs::file::IndexForKey_64bc80));
}

// 64BE28..6E: an invalid signed span has zero slope but still performs the
// native wrapped knot reads. The original value cell is re-read after search.
__attribute__((naked, noipa))
::nfs::math::Calculation InterpolateEnvelope(const EnvelopeInterval*, const volatile float*, int) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ebp\n\t"
        ".cfi_def_cfa_offset 8\n\t"
        ".cfi_offset 5,-8\n\t"
        "mov ebp,esp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "push ebx\n\t"
        ".cfi_offset 3,-12\n\t"
        "push esi\n\t"
        ".cfi_offset 6,-16\n\t"
        "push edi\n\t"
        ".cfi_offset 7,-20\n\t"
        "and esp,-16\n\t"
        "mov ecx,DWORD PTR [ebp+8]\n\t"
        "mov esi,DWORD PTR [ecx]\n\t"
        "mov edi,DWORD PTR [ecx+4]\n\t"
        "mov edx,DWORD PTR [ebp+12]\n\t"
        "mov eax,DWORD PTR [ebp+16]\n\t"
        "test eax,eax\n\t"
        "jl 1f\n\t"
        "add edi,-2\n\t"
        "cmp eax,edi\n\t"
        "jg 1f\n\t"
        "fld DWORD PTR [esi+eax*8+12]\n\t"
        "fsub DWORD PTR [esi+eax*8+4]\n\t"
        "fld DWORD PTR [esi+eax*8+8]\n\t"
        "fsub DWORD PTR [esi+eax*8]\n\t"
        "fdivp st(1),st\n\t"
        "jmp 2f\n\t"
        "1:\n\t"
        "fld DWORD PTR [" NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "]\n\t"
        "2:\n\t"
        "fld DWORD PTR [edx]\n\t"
        "fsub DWORD PTR [esi+eax*8]\n\t"
        "fmulp st(1),st\n\t"
        "fadd DWORD PTR [esi+eax*8+4]\n\t"
        "lea esp,[ebp-12]\n\t"
        "pop edi\n\t"
        ".cfi_restore 7\n\t"
        "pop esi\n\t"
        ".cfi_restore 6\n\t"
        "pop ebx\n\t"
        ".cfi_restore 3\n\t"
        "mov esp,ebp\n\t"
        "pop ebp\n\t"
        ".cfi_restore 5\n\t"
        ".cfi_def_cfa 4,4\n\t"
        "ret\n\t"
        ".att_syntax prefix\n\t");
}

// 64C274..283: preserve wide gateScale*phase into the accepted ST0 _ftol.
__attribute__((naked, noipa))
unsigned HasEnvelopePhase(tShaker*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ebp\n\t"
        ".cfi_def_cfa_offset 8\n\t"
        ".cfi_offset 5,-8\n\t"
        "mov ebp,esp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "push ebx\n\t"
        ".cfi_offset 3,-12\n\t"
        "push esi\n\t"
        ".cfi_offset 6,-16\n\t"
        "push edi\n\t"
        ".cfi_offset 7,-20\n\t"
        "and esp,-16\n\t"
        "mov esi,DWORD PTR [ebp+8]\n\t"
        "fld DWORD PTR [esi+0x1c]\n\t"
        "fmul DWORD PTR [esi+0x14]\n\t"
        "call " NFS_ASM_TRUNCATE_X87 "\n\t"
        "not al\n\t"
        "and eax,1\n\t"
        "lea esp,[ebp-12]\n\t"
        "pop edi\n\t"
        ".cfi_restore 7\n\t"
        "pop esi\n\t"
        ".cfi_restore 6\n\t"
        "pop ebx\n\t"
        ".cfi_restore 3\n\t"
        "mov esp,ebp\n\t"
        "pop ebp\n\t"
        ".cfi_restore 5\n\t"
        ".cfi_def_cfa 4,4\n\t"
        "ret\n\t"
        ".att_syntax prefix\n\t");
}

// Sample passes a snapshot of phase to Evaluate, so its later actual-cell
// reload belongs to this outgoing copy, not to a possibly changed shaker phase.
__attribute__((naked, noipa))
::nfs::math::Calculation ReadShakerEnvelope(tEnvelope*, tShaker*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ebp\n\t"
        ".cfi_def_cfa_offset 8\n\t"
        ".cfi_offset 5,-8\n\t"
        "mov ebp,esp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "push ebx\n\t"
        ".cfi_offset 3,-12\n\t"
        "push esi\n\t"
        ".cfi_offset 6,-16\n\t"
        "push edi\n\t"
        ".cfi_offset 7,-20\n\t"
        "and esp,-16\n\t"
        "mov ecx,DWORD PTR [ebp+8]\n\t"
        "mov edx,DWORD PTR [ebp+12]\n\t"
        "push DWORD PTR [edx+0x14]\n\t"
        "call %P[evaluate]\n\t"
        "lea esp,[ebp-12]\n\t"
        "pop edi\n\t"
        ".cfi_restore 7\n\t"
        "pop esi\n\t"
        ".cfi_restore 6\n\t"
        "pop ebx\n\t"
        ".cfi_restore 3\n\t"
        "mov esp,ebp\n\t"
        "pop ebp\n\t"
        ".cfi_restore 5\n\t"
        ".cfi_def_cfa 4,4\n\t"
        "ret\n\t"
        ".att_syntax prefix\n\t"
        : : [evaluate] "i"(&::nfs::math::tEnvelope_GetValue));
}

// 64C29D..2C1: retain Y and raw Z before reading the actual output cell.
// Thus output may overlap direction without changing the later two products.
// Factor is carried as extended precision; no intermediate DWORD rounding.
__attribute__((naked, noipa))
unsigned long long WriteShakerSample(tShaker*, float* volatile*, ::nfs::math::Calculation) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ebp\n\t"
        ".cfi_def_cfa_offset 8\n\t"
        ".cfi_offset 5,-8\n\t"
        "mov ebp,esp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "push ebx\n\t"
        ".cfi_offset 3,-12\n\t"
        "push esi\n\t"
        ".cfi_offset 6,-16\n\t"
        "push edi\n\t"
        ".cfi_offset 7,-20\n\t"
        "and esp,-16\n\t"
        "mov esi,DWORD PTR [ebp+8]\n\t"
        "mov edi,DWORD PTR [ebp+12]\n\t"
        "fld TBYTE PTR [ebp+16]\n\t"
        "fld DWORD PTR [esi+4]\n\t"
        "mov ecx,DWORD PTR [esi+8]\n\t"
        "mov eax,DWORD PTR [edi]\n\t"
        "fld st(1)\n\t"
        "fmul DWORD PTR [esi]\n\t"
        "push ecx\n\t"
        "fstp DWORD PTR [eax]\n\t"
        "fmul st,st(1)\n\t"
        "fstp DWORD PTR [eax+4]\n\t"
        "fld DWORD PTR [esp]\n\t"
        "fmul st,st(1)\n\t"
        "fstp DWORD PTR [eax+8]\n\t"
        "fstp st(0)\n\t"
        "mov edx,DWORD PTR [esp]\n\t"
        "add esp,4\n\t"
        "lea esp,[ebp-12]\n\t"
        "pop edi\n\t"
        ".cfi_restore 7\n\t"
        "pop esi\n\t"
        ".cfi_restore 6\n\t"
        "pop ebx\n\t"
        ".cfi_restore 3\n\t"
        "mov esp,ebp\n\t"
        "pop ebp\n\t"
        ".cfi_restore 5\n\t"
        ".cfi_def_cfa 4,4\n\t"
        "ret\n\t"
        ".att_syntax prefix\n\t");
}

// 64C1D0..217: snapshot Y, actual final word, Z, X, then the actual period.
// Publish envelope/key/period before X, final word before Y/Z. Multiplication
// by the live minus-one DWORD is intentional; replacing it by FCHS is different.
__attribute__((naked, noipa))
unsigned long long SeedShaker(tShaker*, ShakerArmArguments*, tEnvelope*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ebp\n\t"
        ".cfi_def_cfa_offset 8\n\t"
        ".cfi_offset 5,-8\n\t"
        "mov ebp,esp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "push ebx\n\t"
        ".cfi_offset 3,-12\n\t"
        "push esi\n\t"
        ".cfi_offset 6,-16\n\t"
        "push edi\n\t"
        ".cfi_offset 7,-20\n\t"
        "and esp,-16\n\t"
        "mov ecx,DWORD PTR [ebp+8]\n\t"
        "mov esi,DWORD PTR [ebp+12]\n\t"
        "mov eax,DWORD PTR [esi]\n\t"
        "fld DWORD PTR [eax+4]\n\t"
        "mov edx,DWORD PTR [esi+8]\n\t"
        "fld DWORD PTR [eax+8]\n\t"
        "fld DWORD PTR [eax]\n\t"
        "mov eax,DWORD PTR [esi+4]\n\t"
        "fmul DWORD PTR [" NFS_ASM_AT(earlySharedFloatNegativeOne, +0x0, 0x00890da8) "]\n\t"
        "mov edi,DWORD PTR [ebp+16]\n\t"
        "mov DWORD PTR [ecx+0x10],edi\n\t"
        "mov DWORD PTR [ecx+0x14],0\n\t"
        "mov DWORD PTR [ecx+0x18],eax\n\t"
        "fstp DWORD PTR [ecx]\n\t"
        "mov DWORD PTR [ecx+0x1c],edx\n\t"
        "fxch st(1)\n\t"
        "fmul DWORD PTR [" NFS_ASM_AT(earlySharedFloatNegativeOne, +0x0, 0x00890da8) "]\n\t"
        "fstp DWORD PTR [ecx+4]\n\t"
        "fmul DWORD PTR [" NFS_ASM_AT(earlySharedFloatNegativeOne, +0x0, 0x00890da8) "]\n\t"
        "fstp DWORD PTR [ecx+8]\n\t"
        "lea esp,[ebp-12]\n\t"
        "pop edi\n\t"
        ".cfi_restore 7\n\t"
        "pop esi\n\t"
        ".cfi_restore 6\n\t"
        "pop ebx\n\t"
        ".cfi_restore 3\n\t"
        "mov esp,ebp\n\t"
        "pop ebp\n\t"
        ".cfi_restore 5\n\t"
        ".cfi_def_cfa 4,4\n\t"
        "ret\n\t"
        ".att_syntax prefix\n\t");
}

__attribute__((noipa)) ::nfs::math::Calculation EvaluateEnvelope(tEnvelope* self,
                                                       const volatile float* actual) {
    return self->Evaluate(*actual);
}
__attribute__((noipa)) unsigned long long SampleShaker(tShaker* self, float* volatile* actual) {
    return self->Sample(*actual);
}
__attribute__((noipa)) unsigned long long ArmShaker(tShaker* self,
                                                  ShakerArmArguments* actual) {
    return self->Arm(*actual);
}
}  // namespace

::nfs::math::Calculation tEnvelope::Evaluate(const volatile float& actualValue) {
    EnvelopeInterval interval;
    if (!CaptureActiveInterval(this, &actualValue, &interval)) {
        return ZeroEnvelopeValue();
    }
    const int span = FindEnvelopeSpan(this, &actualValue);
    return InterpolateEnvelope(&interval, &actualValue, span);
}
unsigned long long tShaker::Sample(float* volatile& actualOutput) {
    ::nfs::math::Calculation factor;
    if (HasEnvelopePhase(this)) {
        tEnvelope* const activeEnvelope = envelope;
        factor = activeEnvelope != nullptr
            ? ReadShakerEnvelope(activeEnvelope, this) : ZeroEnvelopeValue();
    } else {
        factor = ZeroEnvelopeValue();
    }
    return WriteShakerSample(this, &actualOutput, factor);
}
unsigned long long tShaker::Arm(ShakerArmArguments& actual) {
    return SeedShaker(this, &actual, DefaultShakerEnvelope());
}

__attribute__((naked, noipa))
::nfs::math::Calculation NFS_THISCALL tEnvelope_GetValue(void*, float) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ebp\n\t"
        ".cfi_def_cfa_offset 8\n\t"
        ".cfi_offset 5,-8\n\t"
        "mov ebp,esp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "lea eax,[ebp+8]\n\t"
        "push eax\n\t"
        "push ecx\n\t"
        "call %P[dispatch]\n\t"
        "add esp,8\n\t"
        "pop ebp\n\t"
        ".cfi_restore 5\n\t"
        ".cfi_def_cfa 4,4\n\t"
        "ret 4\n\t"
        ".att_syntax prefix\n\t"
        : : [dispatch] "i"(&EvaluateEnvelope));
}
__attribute__((naked, noipa))
float* NFS_THISCALL tShaker_GetValue(void*, float*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ebp\n\t"
        ".cfi_def_cfa_offset 8\n\t"
        ".cfi_offset 5,-8\n\t"
        "mov ebp,esp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "lea eax,[ebp+8]\n\t"
        "push eax\n\t"
        "push ecx\n\t"
        "call %P[dispatch]\n\t"
        "add esp,8\n\t"
        "mov ecx,edx\n\t"
        "pop ebp\n\t"
        ".cfi_restore 5\n\t"
        ".cfi_def_cfa 4,4\n\t"
        "ret 4\n\t"
        ".att_syntax prefix\n\t"
        : : [dispatch] "i"(&SampleShaker));
}
__attribute__((naked, noipa))
void NFS_THISCALL StoreNegatedTriple(void*, const float*, unsigned, unsigned) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ebp\n\t"
        ".cfi_def_cfa_offset 8\n\t"
        ".cfi_offset 5,-8\n\t"
        "mov ebp,esp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "push ecx\n\t"
        ".cfi_offset 1,-12\n\t"
        "lea eax,[ebp+8]\n\t"
        "push eax\n\t"
        "push ecx\n\t"
        "call %P[dispatch]\n\t"
        "add esp,8\n\t"
        "pop ecx\n\t"
        ".cfi_restore 1\n\t"
        "pop ebp\n\t"
        ".cfi_restore 5\n\t"
        ".cfi_def_cfa 4,4\n\t"
        "ret 12\n\t"
        ".att_syntax prefix\n\t"
        : : [dispatch] "i"(&ArmShaker));
}
#endif
}  // namespace nfs::math

#if !defined(__x86_64__)
NFS_BIND_CODE(0x0064bdf0, nfs::math::tEnvelope_GetValue);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x0064bdf0, nfs::math::tEnvelope_GetValue);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x0064c270, nfs::math::tShaker_GetValue);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x0064c270, nfs::math::tShaker_GetValue);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x0064c1d0, nfs::math::StoreNegatedTriple);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x0064c1d0, nfs::math::StoreNegatedTriple);
#endif
