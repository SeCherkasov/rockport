#include "game/camera/controllers/camera_transition_state.h"
#include "core/hook.h"

namespace nfs::math {
float NFS_STDCALL NearestTurn(float reference, float angle);
}
namespace nfs::camera {
namespace {
unsigned LoadRaw(const void* address) {
    unsigned word;
    __builtin_memcpy(&word, address, sizeof(word));
    asm volatile("" : : : "memory");
    return word;
}
void CopyPrimary(CameraTransitionState::Snapshot& output,
                 const CameraTransitionState::Snapshot& input) {
    // These are sequential word publications, including the target clone
    // later overwritten by arguments: those arguments may alias this state.
    for (unsigned channel = 0; channel != 5; ++channel) {
        output.primary[channel] = input.primary[channel];
        asm volatile("" : : : "memory");
    }
}
void CopyAuxiliary(volatile unsigned* output, const volatile unsigned* input) {
    // X is raw; Y/Z pass through x87 and F32 stores, including NaN quieting.
    asm volatile(
        "flds 4(%[input])\n\tflds 8(%[input])\n\t"
        "movl (%[input]),%%eax\n\tmovl %%eax,(%[output])\n\t"
        "fxch %%st(1)\n\tfstps 4(%[output])\n\tfstps 8(%[output])"
        : : [input] "r"(input), [output] "r"(output)
        : "eax", "st", "st(1)", "memory");
}

// Keep the two argument words raw until the accepted stdcall provider reads
// them. A C++ float argument would permit an extra FLD/FSTP before its call.
__attribute__((naked, noinline, noipa))
void AlignChannel(volatile unsigned*, const volatile unsigned*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "pushl %%esi\n\t.cfi_offset 6,-12\n\t"
        "movl 8(%%ebp),%%esi\n\tmovl 12(%%ebp),%%eax\n\t"
        "pushl (%%esi)\n\tpushl (%%eax)\n\tcall %c[nearest]\n\tfstps (%%esi)\n\t"
        "popl %%esi\n\t.cfi_restore 6\n\t"
        "popl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [nearest] "i"(&::nfs::math::NearestTurn) : "memory");
    __builtin_unreachable();
}
__attribute__((noinline, noipa))
void SeedIncoming(CameraTransitionState* state, CameraTransitionSeedInput* input) {
    state->SeedFull(*input);
}
} // namespace

const float* CameraTransitionState::SeedSnapshots(CameraTransitionSeedInput& incoming) {
    CopyPrimary(previous, current);
    CopyAuxiliary(previous.auxiliary, current.auxiliary);
    CopyPrimary(target, current);

    const float* place;
    // The original place pointer is captured between target X and Y/Z
    // publication. Either destination can overlap its original stack cell.
    asm volatile(
        "flds 4(%[input])\n\tflds 8(%[input])\n\t"
        "movl (%[input]),%%eax\n\tmovl %%eax,(%[output])\n\tfxch %%st(1)\n\t"
        "movl %[actualPlace],%[place]\n\t"
        "fstps 4(%[output])\n\tfstps 8(%[output])"
        : [place] "=&r"(place)
        : [input] "r"(current.auxiliary), [output] "r"(target.auxiliary),
          [actualPlace] "m"(incoming.place)
        : "eax", "st", "st(1)", "memory");
    return place;
}

void CameraTransitionState::PublishTarget(const float* place,
                                         CameraTransitionSeedInput& incoming) {
    for (unsigned axis = 0; axis != 3; ++axis) {
        target.primary[axis] = LoadRaw(place + axis);
        asm volatile("" : : : "memory");
    }
    target.primary[3] = incoming.first;
    asm volatile("" : : : "memory");
    target.primary[4] = incoming.second;
    asm volatile("" : : : "memory");
    const float* const auxiliary = incoming.auxiliary;
    unsigned before;
    // Native holds Z/Y before reading raw X; it captures the original
    // 'before' cell after X publication but before the final F32 Z store.
    asm volatile(
        "flds 8(%[input])\n\tflds 4(%[input])\n\tmovl (%[input]),%%eax\n\t"
        "fstps 4(%[output])\n\tmovl %%eax,(%[output])\n\t"
        "movl %[actualBefore],%[before]\n\tfstps 8(%[output])"
        : [before] "=&r"(before)
        : [input] "r"(auxiliary), [output] "r"(target.auxiliary),
          [actualBefore] "m"(incoming.before)
        : "eax", "st", "st(1)", "memory");
    unk_12c = before;
    asm volatile("" : : : "memory");
    unk_130 = incoming.after;
    asm volatile("" : : : "memory");
}

void CameraTransitionState::AlignTargetTurns() {
    AlignChannel(&target.primary[0], &previous.primary[0]);
    AlignChannel(&target.primary[1], &previous.primary[1]);
    AlignChannel(&target.primary[3], &previous.primary[3]);
}
void CameraTransitionState::CommitTransition(CameraTransitionSeedInput& incoming) {
    transitionReset = 0;
    asm volatile("" : : : "memory");
    completionParameter = incoming.last;
}
void CameraTransitionState::Preset(unsigned value) {
    using PresetFn = void NFS_THISCALL(void*, unsigned);
    ::nfs::CodeAt<PresetFn>(0x00476f30u)(this, value);
}

void CameraTransitionState::SeedFull(CameraTransitionSeedInput& incoming) {
    phase = 0;
    asm volatile("" : : : "memory");
    const float* const place = SeedSnapshots(incoming);
    PublishTarget(place, incoming);
    AlignTargetTurns();
    CommitTransition(incoming);
}

__attribute__((naked, noinline, noipa))
void NFS_THISCALL SeedCameraTransitionState(CameraTransitionState*, const float*,
    unsigned, unsigned, const float*, unsigned, unsigned, unsigned) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %c[body]\n\taddl $8,%%esp\n\t"
        "popl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret $28"
        : : [body] "i"(&SeedIncoming) : "memory");
    __builtin_unreachable();
}
} // namespace nfs::camera
NFS_BIND_CODE(0x004770b0, nfs::camera::SeedCameraTransitionState);
NFS_DIAGNOSTIC_CODE(0x004770b0, nfs::camera::SeedCameraTransitionState);
