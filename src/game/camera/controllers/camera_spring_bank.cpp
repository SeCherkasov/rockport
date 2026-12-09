#include "game/camera/controllers/camera_spring_bank.h"
#if defined(__i386__)
#include "core/original_data/location.h"

#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Accepted provider declarations only. The scalar/three-axis setters retain
// their existing bodies and native thiscall3 signatures.
namespace nfs::math { void StepSpring(void*); }
namespace nfs::dead {
template <auto Scale, unsigned S0, unsigned C0, unsigned F0, unsigned S1,
          unsigned C1, unsigned F1, unsigned S2, unsigned C2, unsigned F2>
void NFS_THISCALL WriteThreeMarkedScaled(void*, float, float, float);
template <unsigned S0, unsigned C0, unsigned F0, unsigned S1, unsigned C1,
          unsigned F1, unsigned S2, unsigned C2, unsigned F2>
void NFS_THISCALL WriteThreeMarked(void*, float, float, float);
}
namespace nfs::camera {
template <unsigned S0, unsigned C0, unsigned F0, unsigned S1, unsigned C1,
          unsigned F1, unsigned S2, unsigned C2, unsigned F2>
void NFS_THISCALL WriteThreeMarked(void*, float, float, float);

namespace {
constexpr unsigned OneWord = 0x3f800000u;
constexpr auto SetFirstValues = &dead::WriteThreeMarkedScaled<
    NFS_COPY_LOCATION(rdata_00894B48),4,12,44,48,56,88,92,100,132>;
constexpr auto SetFirstSlopes = &dead::WriteThreeMarkedScaled<
    NFS_COPY_LOCATION(rdata_00894B48),12,4,44,56,48,88,100,92,132>;
constexpr auto SetFirstTargets = &dead::WriteThreeMarked<
    8,16,44,52,60,88,96,104,132>;
constexpr auto SetSecondValues = &dead::WriteThreeMarked<
    136,144,176,180,188,220,224,232,264>;
constexpr auto SetSecondTargets = &dead::WriteThreeMarked<
    140,148,176,184,192,220,228,236,264>;
constexpr auto SetSecondSlopes = &WriteThreeMarked<
    144,136,176,188,180,220,232,224,264>;

// Native 477CDB..477CF8 publishes the table with the first two words
// already pending. Both uniform constructors own their incoming tag/value.
__attribute__((naked, noipa))
void InitializeTriplets(CameraSpringBank*) {
    asm volatile(
        "pushl %%ebp\n\t"
        ".cfi_def_cfa_offset 8\n\t"
        ".cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "pushl %%ebx\n\t"
        ".cfi_offset 3,-12\n\t"
        "pushl %%esi\n\t"
        ".cfi_offset 6,-16\n\t"
        "pushl %%edi\n\t"
        ".cfi_offset 7,-20\n\t"
        "movl 8(%%ebp),%%esi\n\t"
        "pushl $0x3f800000\n\t"
        "pushl $1\n\t"
        "leal 4(%%esi),%%ecx\n\t"
        "movl $%c[table],(%%esi)\n\t"
        "call %c[initialize]\n\t"
        "pushl $0x3f800000\n\t"
        "pushl $1\n\t"
        "leal 136(%%esi),%%ecx\n\t"
        "call %c[initialize]\n\t"
        "popl %%edi\n\t"
        ".cfi_restore 7\n\t"
        "popl %%esi\n\t"
        ".cfi_restore 6\n\t"
        "popl %%ebx\n\t"
        ".cfi_restore 3\n\t"
        "leave\n\t"
        ".cfi_restore 5\n\t"
        ".cfi_def_cfa 4,4\n\t"
        "ret\n\t"
        : : [table] "i"(NFS_AT(rdata_00894B48,
    __builtin_offsetof(::nfs::copy::Rdata_00894B48, field_04))),
            [initialize] "i"(&InitializeUniformCameraMotionCurves) : "memory");
}

// A zero word is pending throughout the second scalar's initialization;
// two more precede publication of the bank tail (477D49..477DAA).
__attribute__((naked, noipa))
void InitializeSecondScalarAndTail(CameraSpringBank*) {
    asm volatile(
        "pushl %%ebp\n\t"
        ".cfi_def_cfa_offset 8\n\t"
        ".cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "pushl %%ebx\n\t"
        ".cfi_offset 3,-12\n\t"
        "pushl %%esi\n\t"
        ".cfi_offset 6,-16\n\t"
        "pushl %%edi\n\t"
        ".cfi_offset 7,-20\n\t"
        "movl 8(%%ebp),%%esi\n\t"
        "pushl $0\n\t"
        "movl $0,312(%%esi)\n\t"
        "movl $0,316(%%esi)\n\t"
        "movl $0,320(%%esi)\n\t"
        "movl $0,324(%%esi)\n\t"
        "movl $0,344(%%esi)\n\t"
        "movl $0x3f800000,348(%%esi)\n\t"
        "movw $0,352(%%esi)\n\t"
        "movw $1,354(%%esi)\n\t"
        "movl $0,328(%%esi)\n\t"
        "movl $0,332(%%esi)\n\t"
        "movl $0,336(%%esi)\n\t"
        "movl $0,340(%%esi)\n\t"
        "pushl $0\n\t"
        "pushl $0\n\t"
        "movl %%esi,%%ecx\n\t"
        "movl $0x3f800000,356(%%esi)\n\t"
        "movl $0,360(%%esi)\n\t"
        "movl $0,364(%%esi)\n\t"
        "call %c[values]\n\t"
        "popl %%edi\n\t"
        ".cfi_restore 7\n\t"
        "popl %%esi\n\t"
        ".cfi_restore 6\n\t"
        "popl %%ebx\n\t"
        ".cfi_restore 3\n\t"
        "leave\n\t"
        ".cfi_restore 5\n\t"
        ".cfi_def_cfa 4,4\n\t"
        "ret\n\t"
        : : [values] "i"(SetFirstValues) : "memory");
}

// These final setters publish their raw fields with all three outgoing
// zero words pending. Each accepted setter returns with RET12.
__attribute__((naked, noipa))
void ResetTripletSlopes(CameraSpringBank*) {
    asm volatile(
        "pushl %%ebp\n\t"
        ".cfi_def_cfa_offset 8\n\t"
        ".cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "pushl %%ebx\n\t"
        ".cfi_offset 3,-12\n\t"
        "pushl %%esi\n\t"
        ".cfi_offset 6,-16\n\t"
        "pushl %%edi\n\t"
        ".cfi_offset 7,-20\n\t"
        "movl 8(%%ebp),%%esi\n\t"
        "pushl $0\n\t"
        "pushl $0\n\t"
        "pushl $0\n\t"
        "movl %%esi,%%ecx\n\t"
        "movl $0x3f800000,356(%%esi)\n\t"
        "call %c[first]\n\t"
        "pushl $0\n\t"
        "pushl $0\n\t"
        "pushl $0\n\t"
        "movl $0,16(%%esi)\n\t"
        "movl $0,60(%%esi)\n\t"
        "movl $0,104(%%esi)\n\t"
        "movl %%esi,%%ecx\n\t"
        "call %c[second]\n\t"
        "popl %%edi\n\t"
        ".cfi_restore 7\n\t"
        "popl %%esi\n\t"
        ".cfi_restore 6\n\t"
        "popl %%ebx\n\t"
        ".cfi_restore 3\n\t"
        "leave\n\t"
        ".cfi_restore 5\n\t"
        ".cfi_def_cfa 4,4\n\t"
        "ret\n\t"
        : : [first] "i"(SetFirstSlopes), [second] "i"(SetSecondSlopes) : "memory");
}

// The native second cdecl word is held before any callback. Each spring
// receives two words although StepSpring only reads one; all sixteen stay
// pending until the final ADD64 (46C9D0..46CA3D).
__attribute__((naked, noipa))
void AdvanceEightSpringPackets(CameraSpringBank*, unsigned) {
    asm volatile(
        "pushl %%ebp\n\t"
        ".cfi_def_cfa_offset 8\n\t"
        ".cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "pushl %%ebx\n\t"
        ".cfi_offset 3,-12\n\t"
        "pushl %%esi\n\t"
        ".cfi_offset 6,-16\n\t"
        "pushl %%edi\n\t"
        ".cfi_offset 7,-20\n\t"
        "movl 8(%%ebp),%%esi\n\t"
        "movl 12(%%ebp),%%edi\n\t"
        "pushl %%edi\n\t"
        "leal 4(%%esi),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %c[step]\n\t"
        "pushl %%edi\n\t"
        "leal 48(%%esi),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %c[step]\n\t"
        "pushl %%edi\n\t"
        "leal 92(%%esi),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %c[step]\n\t"
        "pushl %%edi\n\t"
        "leal 136(%%esi),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %c[step]\n\t"
        "pushl %%edi\n\t"
        "leal 180(%%esi),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %c[step]\n\t"
        "pushl %%edi\n\t"
        "leal 224(%%esi),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %c[step]\n\t"
        "pushl %%edi\n\t"
        "leal 268(%%esi),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %c[step]\n\t"
        "pushl %%edi\n\t"
        "leal 312(%%esi),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %c[step]\n\t"
        "addl $64,%%esp\n\t"
        "popl %%edi\n\t"
        ".cfi_restore 7\n\t"
        "popl %%esi\n\t"
        ".cfi_restore 6\n\t"
        "popl %%ebx\n\t"
        ".cfi_restore 3\n\t"
        "leave\n\t"
        ".cfi_restore 5\n\t"
        ".cfi_def_cfa 4,4\n\t"
        "ret\n\t"
        : : [step] "i"(&math::StepSpring) : "memory");
}

void InitializeScalar(CameraMotionCurve& curve) {
    curve.currentValueWord = 0;
    curve.currentSlopeWord = 0;
    curve.targetValueWord = 0;
    curve.targetSlopeWord = 0;
    curve.unknown20 = 0;
    curve.valueWord = OneWord;
    curve.phase = 0;
    curve.tag = 1;
    curve.ClearCoefficients();
}

void SeedCurrentValue(CameraMotionCurve& curve) {
    const unsigned previous = curve.targetValueWord;
    curve.currentValueWord = OneWord;
    if (previous != OneWord) curve.phase = 2;
}
void SeedTargetValue(CameraMotionCurve& curve) {
    const unsigned previous = curve.currentValueWord;
    curve.targetValueWord = OneWord;
    if (previous != OneWord) curve.phase = 2;
}

// Preserve the x87 load before the raw zero publication, the second FLD,
// and FUCOMPP parity mask 0x44. Unordered also marks the record as changed.
void ClearCurrentSlope(CameraMotionCurve& curve) {
    asm volatile(
        "flds 12(%[curve])\n\t"
        "movl $0,4(%[curve])\n\t"
        "flds %[zero]\n\t"
        "fucompp\n\tfnstsw %%ax\n\ttestb $0x44,%%ah\n\t"
        "jnp 1f\n\tmovw $2,40(%[curve])\n\t1:"
        : : [curve] "r"(&curve), [zero] "m"(*reinterpret_cast<const float*>(
                NFS_AT(sharedFloatZero)))
        : "eax", "cc", "memory", "st", "st(1)");
}
}  // namespace

CameraSpringBank* CameraSpringBank::Initialize() {
    InitializeTriplets(this);
    InitializeScalar(firstScalar);
    InitializeSecondScalarAndTail(this);
    SetFirstTargets(this, 0.0f, 0.0f, 0.0f);
    SetSecondValues(this, 0.0f, 0.0f, 0.0f);
    SetSecondTargets(this, 0.0f, 0.0f, 0.0f);
    SeedScalarValues();
    ClearScalarSlopes();
    ResetTripletSlopes(this);
    CompleteInitialValues();
    return this;
}
void CameraSpringBank::SeedScalarValues() {
    SeedCurrentValue(firstScalar);
    SeedCurrentValue(secondScalar);
}
void CameraSpringBank::ClearScalarSlopes() {
    ClearCurrentSlope(firstScalar);
    ClearCurrentSlope(secondScalar);
}
void CameraSpringBank::CompleteInitialValues() {
    SeedTargetValue(firstScalar);
    SeedTargetValue(secondScalar);
    for (auto& curve : first.axis) curve.valueWord = OneWord;
    for (auto& curve : second.axis) curve.valueWord = OneWord;
    firstScalar.valueWord = OneWord;
    secondScalar.valueWord = OneWord;
}
void CameraSpringBank::RestoreTable() { table = NFS_AT(rdata_00894B48,
    __builtin_offsetof(::nfs::copy::Rdata_00894B48, field_04)); }
CameraSpringBank* CameraSpringBank::Dispose(unsigned heldFlags) {
    // Native tests the original flags before publishing the table. Keep
    // that captured condition across possible aliases of the receiver.
    const unsigned release = heldFlags & 1u;
    asm volatile("" : : "r"(release) : "memory");
    RestoreTable();
    if (release != 0) memory::runtime::Release(this);
    return this;
}
void CameraSpringBank::Advance(unsigned heldSecondWord) {
    AdvanceEightSpringPackets(this, heldSecondWord);
}
unsigned CameraSpringBank::Dispatch(const volatile unsigned& actualValue) {
    CameraSpringHook* const heldHook = hook;
    if (heldHook == nullptr) return 0;
    return heldHook(this, actualValue);
}

CameraSpringBank* NFS_THISCALL ConstructCameraSpringBank(CameraSpringBank* self) {
    return self->Initialize();
}
void NFS_THISCALL RestoreCameraSpringBankTable(CameraSpringBank* self) {
    self->RestoreTable();
}
CameraSpringBank* NFS_THISCALL DeleteCameraSpringBank(CameraSpringBank* self,
                                                    unsigned flags) {
    return self->Dispose(flags);
}
void AdvanceCameraSpringBank(CameraSpringBank* self, unsigned heldSecondWord) {
    self->Advance(heldSecondWord);
}
__attribute__((noipa, optimize("no-optimize-sibling-calls")))
unsigned NFS_THISCALL DispatchCameraSpringHook(CameraSpringBank* self,
                                              unsigned value) {
    return self->Dispatch(*static_cast<const volatile unsigned*>(&value));
}
}  // namespace nfs::camera

NFS_BIND_CODE(0x0046d030, nfs::camera::RestoreCameraSpringBankTable);
NFS_DIAGNOSTIC_CODE(0x0046d030, nfs::camera::RestoreCameraSpringBankTable);
NFS_BIND_CODE(0x00477cd0, nfs::camera::ConstructCameraSpringBank);
NFS_DIAGNOSTIC_CODE(0x00477cd0, nfs::camera::ConstructCameraSpringBank);
NFS_BIND_CODE(0x00477ec0, nfs::camera::DeleteCameraSpringBank);
NFS_DIAGNOSTIC_CODE(0x00477ec0, nfs::camera::DeleteCameraSpringBank);
NFS_BIND_CODE(0x0046c9d0, nfs::camera::AdvanceCameraSpringBank);
NFS_DIAGNOSTIC_CODE(0x0046c9d0, nfs::camera::AdvanceCameraSpringBank);
NFS_BIND_CODE(0x0046c3c0, nfs::camera::DispatchCameraSpringHook);
NFS_DIAGNOSTIC_CODE(0x0046c3c0, nfs::camera::DispatchCameraSpringHook);
#else
#include "game/math/curves/camera_spring_curve.h"
#include "game/memory/runtime_memory.h"

namespace nfs::camera {
namespace {
const CameraSpringTable BankTable{AdvanceCameraSpringBank, DispatchCameraSpringHook};
constexpr unsigned OneWord = 0x3f800000u;
}
CameraSpringBank* CameraSpringBank::Initialize() {
    RestoreTable();
    const CameraMotionTag tag = 1;
    first.InitializeUniform(tag, OneWord);
    second.InitializeUniform(tag, OneWord);
    firstScalar.Initialize(tag, OneWord);
    secondScalar.Initialize(tag, OneWord);
    scaleWord = OneWord;
    unknown168 = 0;
    hook = nullptr;
    // The two scalar publications mark the records dirty even though both
    // ends eventually become one. Triplet zero publications compare equal.
    firstScalar.currentValueWord = OneWord;
    firstScalar.targetValueWord = OneWord;
    firstScalar.phase = 2;
    secondScalar.currentValueWord = OneWord;
    secondScalar.targetValueWord = OneWord;
    secondScalar.phase = 2;
    return this;
}
void CameraSpringBank::RestoreTable() { table = &BankTable; }
void CameraSpringBank::Advance([[maybe_unused]] unsigned heldSecondWord) {
    for (auto& curve : first.axis) math::StepCameraSpring(&curve);
    for (auto& curve : second.axis) math::StepCameraSpring(&curve);
    math::StepCameraSpring(&firstScalar);
    math::StepCameraSpring(&secondScalar);
}
unsigned CameraSpringBank::Dispatch(const volatile unsigned& actualValue) {
    CameraSpringHook* const heldHook = hook;
    return heldHook ? heldHook(this, actualValue) : 0;
}
CameraSpringBank* NFS_THISCALL ConstructCameraSpringBank(CameraSpringBank* self) { return self->Initialize(); }
void NFS_THISCALL RestoreCameraSpringBankTable(CameraSpringBank* self) { self->RestoreTable(); }
void AdvanceCameraSpringBank(CameraSpringBank* self, unsigned value) { self->Advance(value); }
unsigned NFS_THISCALL DispatchCameraSpringHook(CameraSpringBank* self, unsigned value) { return self->Dispatch(value); }
}
#endif
