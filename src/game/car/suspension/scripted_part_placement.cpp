#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/math/scalar/inverse_trigonometry.h"
#include "game/math/vectors/vector_constants.h"
#include "game/car/suspension/speed_aimed_part.h"
#include <bit>
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
long double TableAngleScrubbed(float, float);
void CrossProduct_444dc0(const float*, const float*, float*);
void TurnRowsAboutThirdAxis(const void*, float, void*);
void TurnRowsAboutFirstAxis(const void*, float, void*);
void InvertRigidTransformInPlace(void*);
void MultiplyMatricesBuffered(const void*, const void*, void*);
void MakeTurnAboutSecondAxis(float*, float);
}  // namespace nfs::math
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void*, unsigned);
}  // namespace nfs::stl

namespace nfs::car {
typedef void* PlacementPointer __attribute__((may_alias));
typedef unsigned PlacementWord __attribute__((may_alias));
typedef float PlacementFloat __attribute__((may_alias));
struct __attribute__((may_alias)) ScriptedPlacementArguments {
    const float* volatile matrix;
    volatile unsigned snap;
    volatile unsigned step;
};
static_assert(sizeof(ScriptedPlacementArguments) == 12);
static_assert(offsetof(ScriptedPlacementArguments, step) == 8);
struct ScriptedMotion {
    volatile PartPoseWord speedX;
    volatile PartPoseWord speedZ;
    volatile PartPoseWord spin;
};
namespace {
using StepFn = void NFS_THISCALL(void*, unsigned);
using PlaceFn = unsigned char NFS_THISCALL(void*, const float*, const float*);
using IntFn = void NFS_THISCALL(void*, int);
using SetFn = void NFS_THISCALL(void*, const float*);
using GetFn = const float* NFS_THISCALL(void*);
using FillFn = void NFS_THISCALL(void*, float*);
using VoidFn = void NFS_THISCALL(void*);
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    auto* table = *reinterpret_cast<void* volatile*>(object);
    return *reinterpret_cast<Fn* volatile*>(reinterpret_cast<unsigned>(table) + offset);
}
void* PointerAt(const void* object, int offset) {
    return *reinterpret_cast<PlacementPointer volatile*>(
        reinterpret_cast<unsigned>(object) + static_cast<unsigned>(offset));
}
const volatile float& Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}
void CopyWords(volatile PartPoseWord* destination, const void* source, unsigned count) {
    auto* words = static_cast<const volatile PlacementWord*>(source);
    for (unsigned i = 0; i != count; ++i) destination[i].word = words[i];
}
unsigned NegatedWord(const volatile float& value) {
    volatile PartPoseWord negated;
    asm volatile("flds %1; fchs; fstps %0"
        : "=m"(negated.scalar) : "m"(value) : "st", "memory");
    return negated.word;
}
long double Heading(unsigned first, unsigned second) {
    asm volatile("" : "+r"(first), "+r"(second) :: "memory");
    return ::nfs::math::TableAngleScrubbed(
        std::bit_cast<float>(first), std::bit_cast<float>(second));
}
float ClampSine(float value) {
    if (!(value < Constant(NFS_AT_INT(sharedUnitAndBaseInterface))))
        return Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
    if (Constant(NFS_AT_INT(sharedVehicleAndMathNegativeOne)) > value) return -1.0f;
    return value;
}
const float* ZeroVector() {
    return ::nfs::math::vectorConstants.zeroVector;
}
}  // namespace

unsigned char SpeedAimedPart::SnapScriptedPose(const float* matrix) {
    void* owner = PointerAt(this, -0x48);
    const unsigned char placed = Slot<PlaceFn>(owner, 0x68)(owner, matrix + 12, matrix + 8);
    owner = PointerAt(this, -0x48);
    Slot<IntFn>(owner, 0x94)(owner, 0);
    CopyWords(scriptedPose, matrix, 16);
    void* rigid = rigidBody;
    Slot<SetFn>(rigid, 0x60)(rigid, ZeroVector());
    rigid = rigidBody;
    Slot<SetFn>(rigid, 0x64)(rigid, ZeroVector());
    Slot<VoidFn>(this, 0x1c)(this);
    return placed;
}

void SpeedAimedPart::CalculateScriptedMotion(
    const float* matrix, ScriptedPlacementArguments& arguments, ScriptedMotion& motion) {
    // The first heading callback runs even when the late step disables rates.
    unsigned headingX = NegatedWord(*reinterpret_cast<const volatile float*>(matrix + 8));
    unsigned headingZ = *reinterpret_cast<const volatile PlacementWord*>(matrix + 10);
    (void)Heading(headingZ, headingX);
    const float step = *reinterpret_cast<volatile PlacementFloat*>(&arguments.step);
    if (!(step > Constant(NFS_AT_INT(sharedVehicleAndMathEpsilon)))) {
        motion.speedX.word = 0;
        motion.speedZ.word = 0;
        motion.spin.word = 0;
        return;
    }
    const long double travelX = static_cast<long double>(matrix[12]) - scriptedPose[12].scalar;
    unsigned oldHeadingZ = scriptedPose[10].word;
    asm volatile("" : "+r"(oldHeadingZ) :: "memory");
    const long double travelZ = static_cast<long double>(matrix[14]) - scriptedPose[14].scalar;
    // FST32 retains the wide reciprocal for both travel products.
    long double rate = Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) /
        static_cast<long double>(*reinterpret_cast<volatile PlacementFloat*>(&arguments.step));
    volatile float roundedRate;
    asm volatile("fsts %0" : "=m"(roundedRate) : "t"(rate) : "memory");
    motion.speedX.scalar = static_cast<float>(rate * travelX);
    motion.speedZ.scalar = static_cast<float>(rate * travelZ);
    headingX = NegatedWord(scriptedPose[8].scalar);
    volatile float before = static_cast<float>(Heading(oldHeadingZ, headingX));
    headingX = NegatedWord(*reinterpret_cast<const volatile float*>(matrix + 8));
    headingZ = *reinterpret_cast<const volatile PlacementWord*>(matrix + 10);
    const long double after = Heading(headingZ, headingX);
    motion.spin.scalar = static_cast<float>(
        (after * Constant(NFS_AT_INT(sharedFullTurnRadians)) -
         static_cast<long double>(before) * Constant(NFS_AT_INT(sharedFullTurnRadians))) * roundedRate);
}

void SpeedAimedPart::PublishScriptedMotion(const float* matrix, const ScriptedMotion& motion) {
    CopyWords(scriptedPose, matrix, 16);
    PartPoseWord position[3];
    void* rigid = rigidBody;
    CopyWords(position, Slot<GetFn>(rigid, 0x20)(rigid), 3);
    position[0].word = scriptedPose[12].word;
    position[2].word = scriptedPose[14].word;
    rigid = rigidBody;
    Slot<SetFn>(rigid, 0x5c)(rigid, reinterpret_cast<const float*>(position));

    PartPoseWord velocity[3];
    rigid = rigidBody;
    CopyWords(velocity, Slot<GetFn>(rigid, 0x24)(rigid), 3);
    velocity[0].word = motion.speedX.word;
    velocity[2].word = motion.speedZ.word;
    rigid = rigidBody;
    Slot<SetFn>(rigid, 0x60)(rigid, reinterpret_cast<const float*>(velocity));

    PartPoseWord turning[3];
    rigid = rigidBody;
    CopyWords(turning, Slot<GetFn>(rigid, 0x28)(rigid), 3);
    turning[1].word = motion.spin.word;
    rigid = rigidBody;
    Slot<SetFn>(rigid, 0x64)(rigid, reinterpret_cast<const float*>(turning));
}

void SpeedAimedPart::CorrectScriptedOrientation() {
    float frame[16];
    void* rigid = rigidBody;
    Slot<FillFn>(rigid, 0x40)(rigid, frame);
    float cross[4];  // CrossProduct writes the fourth word too.
    ::nfs::math::CrossProduct_444dc0(frame + 4,
        const_cast<const float*>(&scriptedPose[4].scalar), cross);
    const float sineX = ClampSine(cross[0]);
    volatile float angleX = static_cast<float>(::nfs::math::ArcSine(sineX) * Constant(NFS_AT_INT(sharedTurnsPerRadian)));
    const float sineZ = ClampSine(cross[2]);
    const long double angleZ = ::nfs::math::ArcSine(sineZ) * Constant(NFS_AT_INT(sharedTurnsPerRadian));
    long double reach = static_cast<long double>(correctionLimit.scalar) *
        Constant(NFS_AT_INT(sharedFloatOne720th));
    volatile float limit;
    asm volatile("fsts %0" : "=m"(limit) : "t"(reach) : "memory");
    asm volatile("fchs" : "+t"(reach));
    volatile float lower = static_cast<float>(reach);
    long double keptZ = angleZ < limit ? angleZ : static_cast<long double>(limit);
    if (lower > keptZ) keptZ = lower;
    float keptX = angleX < limit ? static_cast<float>(angleX) : static_cast<float>(limit);
    if (lower > keptX) keptX = lower;
    volatile float roundedKeptX = keptX;
    if (keptZ != angleZ)
        ::nfs::math::TurnRowsAboutThirdAxis(frame, static_cast<float>(angleZ - keptZ), frame);
    if (roundedKeptX != angleX)
        ::nfs::math::TurnRowsAboutFirstAxis(frame, static_cast<float>(angleX - roundedKeptX), frame);
    float inverse[16];
    CopyWords(reinterpret_cast<PartPoseWord*>(inverse), frame, 16);
    ::nfs::math::InvertRigidTransformInPlace(inverse);
    float relative[16];
    ::nfs::math::MultiplyMatricesBuffered(inverse,
        const_cast<const float*>(&scriptedPose[0].scalar), relative);
    volatile float yaw = static_cast<float>(Heading(
        *reinterpret_cast<const PlacementWord*>(relative + 8),
        *reinterpret_cast<const PlacementWord*>(relative + 10)));
    ::nfs::math::MakeTurnAboutSecondAxis(relative, yaw);
    ::nfs::math::MultiplyMatricesBuffered(relative, frame, frame);
    rigid = rigidBody;
    Slot<SetFn>(rigid, 0x70)(rigid, frame);
}

unsigned char SpeedAimedPart::SetScriptedPose(ScriptedPlacementArguments& arguments) {
    unsigned firstStep = arguments.step;
    asm volatile("" : "+r"(firstStep) :: "memory");
    void* const base = reinterpret_cast<void*>(reinterpret_cast<unsigned>(this) - 0x90u);
    Slot<StepFn>(base, 0x28)(base, firstStep);
    unsigned char snap = *reinterpret_cast<volatile unsigned char*>(&arguments.snap);
    asm volatile("" : "+r"(snap) :: "memory");
    const float* matrix = arguments.matrix;
    asm volatile("" : "+r"(matrix) :: "memory");
    if (snap) return SnapScriptedPose(matrix);
    ScriptedMotion motion;
    CalculateScriptedMotion(matrix, arguments, motion);
    PublishScriptedMotion(matrix, motion);
    CorrectScriptedOrientation();
    return 1;
}

void SpeedAimedPart::ResetPlacement() {
    void* const part = resetPart;
    Slot<VoidFn>(part, 0x4)(part);
    resetWord6c = 0;
    unk_70 = 0;
    unk_71 = 0;
    correctionLimit.word = 0x42700000u;
    unk_60 = 0;
    unk_64 = 0;
    void* const owner = PointerAt(this, -0x5c);
    void* const list = PointerAt(owner, 0x4);
    void* const found = ::nfs::stl::SortedFindValue8(list, CodeAddress(0x00620460u));
    if (found) Slot<VoidFn>(found, 0x8)(found);
}

__attribute__((force_align_arg_pointer, noinline, used))
unsigned char ScriptedPlacementBorrowed(SpeedAimedPart* self, ScriptedPlacementArguments* arguments) {
    return self->SetScriptedPose(*arguments);
}
__attribute__((naked, noipa))
unsigned char NFS_THISCALL SpeedAimedPart::ScriptedPoseEntry(void*, const float*, unsigned, float) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12"
                 :: "i"(&ScriptedPlacementBorrowed) : "memory");
}
void NFS_THISCALL SpeedAimedPart::ResetPlacementEntry(void* self) {
    static_cast<SpeedAimedPart*>(self)->ResetPlacement();
}
}  // namespace nfs::car
NFS_BIND_CODE(0x00691110, nfs::car::SpeedAimedPart::ScriptedPoseEntry);
NFS_DIAGNOSTIC_CODE(0x00691110, nfs::car::SpeedAimedPart::ScriptedPoseEntry);
NFS_BIND_CODE(0x006a0100, nfs::car::SpeedAimedPart::ResetPlacementEntry);
NFS_DIAGNOSTIC_CODE(0x006a0100, nfs::car::SpeedAimedPart::ResetPlacementEntry);
