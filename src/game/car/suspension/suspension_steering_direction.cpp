#if defined(__i386__)
#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/car/suspension/suspension_wheel_forces.h"
#include "core/hook.h"
#include "game/math/transforms/transform.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {

struct SteeringDirectionFrame {
    const ChassisState* state;
    float* scratch;
};

namespace {
using AliasWord = unsigned __attribute__((may_alias));
const volatile float& DegreesToTurns() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedTurnsPerDegree));
}
const volatile float& RadiansPerTurn() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedFullTurnRadians));
}
static_assert(offsetof(ChassisState, steering) == 0x8c);
}  // namespace

void SteeredWheelSuspension::PrepareSteeringVector(
    const volatile unsigned* originalWords, SteeringDirectionFrame& frame) {
    const ChassisState* state;
    float* scratch;
    // Keep the degree product wide after publishing F32. Frame and scratch
    // are borrowed before that store; the original output cell stays unread.
    asm volatile(
        "flds %[scale]\n\t"
        "movl 0(%[words]), %[state]\n\t"
        "fmuls 0x8c(%[state])\n\t"
        "movl 4(%[words]), %[scratch]\n\t"
        "fsts %[degrees]\n\t"
        "fmuls %[turn]\n\t"
        "movl $0, 4(%[scratch])\n\t"
        "fmuls %[radians]\n\t"
        "fld %%st(0)\n\t"
        "fcos\n\t"
        "fstps 8(%[scratch])\n\t"
        "fsin\n\t"
        "fstps 0(%[scratch])"
        : [state] "=&r"(state), [scratch] "=&r"(scratch),
          [degrees] "=m"(steeringAngleDegrees)
        : [words] "r"(originalWords), [scale] "m"(steeringAngleScale),
          [turn] "m"(DegreesToTurns()), [radians] "m"(RadiansPerTurn())
        : "st", "st(1)", "memory");
    frame.state = state;
    frame.scratch = scratch;
}

float* SteeredWheelSuspension::PublishSteeringDirection(
    const volatile unsigned* originalWords, float* scratch) {
    auto* source = reinterpret_cast<const volatile AliasWord*>(scratch);
    // Native reads the first result before borrowing the late S+12 output.
    const unsigned first = source[0];
    auto* output = reinterpret_cast<volatile AliasWord*>(originalWords[2]);
    output[0] = first;
    output[1] = source[1];
    output[2] = source[2];
    return reinterpret_cast<float*>(const_cast<AliasWord*>(output));
}

float* SteeredWheelSuspension::BuildSteeringDirection(
    const volatile unsigned* originalWords) {
    SteeringDirectionFrame frame;
    PrepareSteeringVector(originalWords, frame);
    // The accepted transform supports the in-place source/result packet.
    math::TransformVector_401670(frame.scratch, frame.state, frame.scratch);
    return PublishSteeringDirection(originalWords, frame.scratch);
}

__attribute__((force_align_arg_pointer)) float*
SteeredWheelSuspension::BuildSteeringDirectionBorrowed(
    SteeredWheelSuspension* owner, const volatile unsigned* originalWords) {
    return owner->BuildSteeringDirection(originalWords);
}

__attribute__((naked, noipa)) float* NFS_THISCALL
SteeredWheelSuspension::BuildSteeringDirectionEntry(
    void*, const void*, float*, float*) {
    // Borrow the three actual caller homes; the transform may change S+12.
    asm volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $12"
        : : "i"(&BuildSteeringDirectionBorrowed) : "memory");
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0068fd00, nfs::car::SteeredWheelSuspension::BuildSteeringDirectionEntry);
NFS_DIAGNOSTIC_CODE(0x0068fd00, nfs::car::SteeredWheelSuspension::BuildSteeringDirectionEntry);

#else
#include "game/car/suspension/suspension_wheel_forces.h"
#include "game/math/transforms/transform.h"
#include "game/math/calculation.h"
#include "game/math/native_transcendentals.h"
#include <bit>
namespace nfs::car {
float* SteeredWheelSuspension::BuildSteeringDirection(SteeringDirectionArguments& arguments) {
    return math::WithPrecision([&]<class Real>()->float* {
        const auto* const state=arguments.state;
        float* const scratch=arguments.scratch;
        const Real degrees=Real(steeringAngleScale)*state->steering.value;
        volatile float rounded=degrees;steeringAngleDegrees=rounded;
        const Real angle=(degrees*std::bit_cast<float>(0x3b360b61u))*std::bit_cast<float>(0x40c90fdbu);
        scratch[1]=0;
        rounded=::nfs::Cosine(angle);scratch[2]=rounded;
        rounded=::nfs::Sine(angle);scratch[0]=rounded;
        math::TransformVector_401670(scratch,state,scratch);
        using Word=unsigned __attribute__((may_alias));
        const auto* source=reinterpret_cast<const volatile Word*>(scratch);
        const unsigned first=source[0];
        float* const output=arguments.output;
        auto* target=reinterpret_cast<volatile Word*>(output);
        target[0]=first;target[1]=source[1];target[2]=source[2];
        return output;
    });
}
float* SteeredWheelSuspension::BuildSteeringDirectionEntry(void* owner,const void* state,float* scratch,float* output){
    SteeringDirectionArguments arguments{static_cast<const ChassisState*>(state),scratch,output};
    return static_cast<SteeredWheelSuspension*>(owner)->BuildSteeringDirection(arguments);
}
}
#endif
