#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/view_state_publication_gate.h"
#include "game/math/scalar/fixed_point16_scale.h"
#include "game/camera/controllers/camera_aim_frame.h"
#include "game/camera/movers/input_driven_camera_mover.h"
#include "core/hook.h"
#include "game/math/matrices/matrix.h"
#include "game/math/scalar/fixedangle.h"
#include "game/math/scalar/sine.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::math {
void NormaliseThreeScaled(float*,const float*,float);
void NFS_THISCALL PublishFrameDeltas_4700d0(void*,const void*,float);
}
namespace nfs::camera {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
}
struct InputDrivenCameraMover::FrameState {
    alignas(16) float gap[3];
    int heading;
    unsigned short kick;
    unsigned boostA,boostB;
};
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void InputDrivenCameraMover::RefreshDrift() {
    // 0x0047E7BC..0x0047E7D4: only equality skips; unordered runs.
    // FUCOMPP, its status word and AH parity also retain the two-slot peak.
    unsigned char refresh;
    asm volatile("flds " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
                 "flds " NFS_ASM_AT(bss_009110F4, +0x0, 0x009110f4) "\n\t"
                 "fucompp\n\t"
                 "fnstsw %%ax\n\t"
                 "testb $0x44, %%ah\n\t"
                 "setp %0"
                 : "=q"(refresh)
                 :
                 : "eax", "cc", "memory", "st", "st(1)");
    if (refresh != 0) {
        struct DriftScratch { float drift[3]; unsigned roundedZ; };
        alignas(16) DriftScratch scratch;
        static_assert(offsetof(DriftScratch,roundedZ)==12);
        // Native47E7EA..47E852: two words precede F8 publication, the
        // third precedes XYZ construction; all three survive Normalize
        // and the first post-call X/Y reads. Scratch stays EBP-independent
        // through the nonvolatile pointer while ESP carries the packet.
        asm volatile("flds " NFS_ASM_AT(bss_009110F8, +0x0, 0x009110f8) "\n\t"
                     "fadds " NFS_ASM_AT(rdata_008945E6, +0x6, 0x008945ec) "\n\t"
                     "pushl $0x41200000\n\t"
                     "pushl %[scratch]\n\t"
                     "fstps " NFS_ASM_AT(bss_009110F8, +0x0, 0x009110f8) "\n\t"
                     "pushl %[scratch]\n\t"
                     "flds " NFS_ASM_AT(data_008EE260, +0x0, 0x008ee260) "\n\t"
                     "fsubs " NFS_ASM_AT(bss_009110E0, +0x0, 0x009110e0) "\n\t"
                     "flds " NFS_ASM_AT(data_008EE264, +0x0, 0x008ee264) "\n\t"
                     "fsubs " NFS_ASM_AT(bss_009110E4, +0x0, 0x009110e4) "\n\t"
                     "flds " NFS_ASM_AT(data_008EE268, +0x0, 0x008ee268) "\n\t"
                     "fsubs " NFS_ASM_AT(bss_009110E8, +0x0, 0x009110e8) "\n\t"
                     "fstps 12(%[scratch])\n\t"
                     "movl 12(%[scratch]), %%eax\n\t"
                     "fxch %%st(1)\n\t"
                     "movl %%eax, 8(%[scratch])\n\t"
                     "fstps (%[scratch])\n\t"
                     "fstps 4(%[scratch])\n\t"
                     "call %c[normalise]\n\t"
                     "flds " NFS_ASM_AT(bss_009110F0, +0x0, 0x009110f0) "\n\t"
                     "movl " NFS_ASM_AT(bss_009110F0, +0x0, 0x009110f0) ", %%ecx\n\t"
                     "fadds (%[scratch])\n\t"
                     "movl " NFS_ASM_AT(bss_009110F4, +0x0, 0x009110f4) ", %%edx\n\t"
                     "flds 4(%[scratch])\n\t"
                     "addl $12,%%esp\n\t"
                     "fadds " NFS_ASM_AT(bss_009110F4, +0x0, 0x009110f4) "\n\t"
                     "movl %%ecx, " NFS_ASM_AT(bss_009110E0, +0x0, 0x009110e0) "\n\t"
                     "flds 8(%[scratch])\n\t"
                     "movl %%edx, " NFS_ASM_AT(bss_009110E4, +0x0, 0x009110e4) "\n\t"
                     "fadds " NFS_ASM_AT(bss_009110F8, +0x0, 0x009110f8) "\n\t"
                     "movl $0, " NFS_ASM_AT(bss_009110F0, +0x0, 0x009110f0) "\n\t"
                     "movl $0, " NFS_ASM_AT(bss_009110F4, +0x0, 0x009110f4) "\n\t"
                     "fstps 12(%[scratch])\n\t"
                     "movl 12(%[scratch]), %%eax\n\t"
                     "fxch %%st(1)\n\t"
                     "movl %%eax, " NFS_ASM_AT(data_008EE268, +0x0, 0x008ee268) "\n\t"
                     "movl " NFS_ASM_AT(bss_009110F8, +0x0, 0x009110f8) ", %%eax\n\t"
                     "fstps " NFS_ASM_AT(data_008EE260, +0x0, 0x008ee260) "\n\t"
                     "movl %%eax, " NFS_ASM_AT(bss_009110E8, +0x0, 0x009110e8) "\n\t"
                     "fstps " NFS_ASM_AT(data_008EE264, +0x0, 0x008ee264) "\n\t"
                     "movl $0, " NFS_ASM_AT(bss_009110F8, +0x0, 0x009110f8) ""
                     : "=m"(scratch)
                     : [scratch] "b"(&scratch),
                       [normalise] "i"(&math::NormaliseThreeScaled)
                     : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
                       "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    }
}

__attribute__((noipa,optimize("no-omit-frame-pointer")))
void InputDrivenCameraMover::ApplyPendingPositions() {
    // 0x0047E8B9..0x0047E8E8: crossed raw X/Z publications follow Y.
    if (Global<const unsigned char>(NFS_AT(bss_00911093)) != 0) {
        asm volatile("flds " NFS_ASM_AT(bss_009110C0, +0x0, 0x009110c0) "\n\t"
                     "movl " NFS_ASM_AT(bss_009110C8, +0x0, 0x009110c8) ", %%ecx\n\t"
                     "movl " NFS_ASM_AT(bss_009110C4, +0x0, 0x009110c4) ", %%edx\n\t"
                     "fchs\n\t"
                     "fstps " NFS_ASM_AT(data_008EE264, +0x0, 0x008ee264) "\n\t"
                     "movl %%ecx, " NFS_ASM_AT(data_008EE260, +0x0, 0x008ee260) "\n\t"
                     "movl %%edx, " NFS_ASM_AT(data_008EE268, +0x0, 0x008ee268) "\n\t"
                     "movb $0, " NFS_ASM_AT(bss_00911093, +0x0, 0x00911093) ""
                     :
                     :
                     : "ecx", "edx", "memory", "st");
    }

    // 0x0047E8EF..0x0047E91C: identical order over the other triple.
    if (Global<const unsigned char>(NFS_AT(bss_00911094)) != 0) {
        asm volatile("flds " NFS_ASM_AT(bss_009110D0, +0x0, 0x009110d0) "\n\t"
                     "movl " NFS_ASM_AT(bss_009110D8, +0x0, 0x009110d8) ", %%eax\n\t"
                     "movl " NFS_ASM_AT(bss_009110D4, +0x0, 0x009110d4) ", %%ecx\n\t"
                     "fchs\n\t"
                     "fstps " NFS_ASM_AT(bss_009110E4, +0x0, 0x009110e4) "\n\t"
                     "movl %%eax, " NFS_ASM_AT(bss_009110E0, +0x0, 0x009110e0) "\n\t"
                     "movl %%ecx, " NFS_ASM_AT(bss_009110E8, +0x0, 0x009110e8) "\n\t"
                     "movb $0, " NFS_ASM_AT(bss_00911094, +0x0, 0x00911094) ""
                     :
                     :
                     : "eax", "ecx", "memory", "st");
    }

}

__attribute__((noipa,optimize("no-omit-frame-pointer")))
void InputDrivenCameraMover::ReadHeading(FrameState& state) {
    auto* const self=this;
    // 0x0047E92A..0x0047E956: three separate DWORD roundings, X/Y/Z.
    auto& gap=state.gap;
    asm volatile("flds " NFS_ASM_AT(bss_009110E0, +0x0, 0x009110e0) "\n\t"
                 "fsubs " NFS_ASM_AT(data_008EE260, +0x0, 0x008ee260) "\n\t"
                 "fstps %[x]\n\t"
                 "flds " NFS_ASM_AT(bss_009110E4, +0x0, 0x009110e4) "\n\t"
                 "fsubs " NFS_ASM_AT(data_008EE264, +0x0, 0x008ee264) "\n\t"
                 "fstps %[y]\n\t"
                 "flds " NFS_ASM_AT(bss_009110E8, +0x0, 0x009110e8) "\n\t"
                 "fsubs " NFS_ASM_AT(data_008EE268, +0x0, 0x008ee268) "\n\t"
                 "fstps %[z]"
                 : [x] "=m"(gap[0]), [y] "=m"(gap[1]), [z] "=m"(gap[2])
                 : : "memory", "st");

    // 0x0047E95A..0x0047E986: each wide product goes directly to _ftol.
    // The first result is pushed only after the second product is formed.
    // gap/self are nonvolatile registers: no compiler ESP-relative operand
    // is evaluated while the two outgoing words are on the stack.
    int heading;
    unsigned short kick;
    asm volatile("flds 4(%[gap])\n\t"
                 "fmuls " NFS_FIXED_POINT16_SCALE_ASM "\n\t"
                 "call %c[truncate]" "\n\t"
                 "flds 0(%[gap])\n\t"
                 "fmuls " NFS_FIXED_POINT16_SCALE_ASM "\n\t"
                 "pushl %%eax\n\t"
                 "call %c[truncate]" "\n\t"
                 "pushl %%eax\n\t"
                 "call %c[angle]" "\n\t"
                 "movw 0x90(%[self]), %%cx\n\t"
                 "addl $8, %%esp"
                 : "=&a"(heading), "=&c"(kick)
                 : [gap] "r"(gap), [self] "r"(self),
                       [angle] "i"(&::nfs::math::FixATan2_45e0d0), [truncate] "i"(&::nfs::math::TruncateX87ToInt64)
                 : "edx", "cc", "memory", "st", "st(1)", "st(2)",
                   "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");

    state.heading=heading;
    state.kick=kick;
}

__attribute__((noipa,optimize("no-omit-frame-pointer")))
void InputDrivenCameraMover::IntegrateHeadingAndLift(FrameState& state,const volatile float& actualStep) {
    auto* const self=this;
    auto& gap=state.gap;
    int heading=state.heading;
    const unsigned short kick=state.kick;
    unsigned char quiet;
    // 0x0047E989..0x0047E9AC: integer gates precede the two FLDs.
    // Only equal takes the quiet branch; unordered remains active.
    asm volatile("testw %w[kick], %w[kick]\n\t"
                 "jne 1f\n\t"
                 "cmpw $0, 0x92(%[self])\n\t"
                 "jne 1f\n\t"
                 "flds " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
                 "flds 0x80(%[self])\n\t"
                 "fucompp\n\t"
                 "fnstsw %%ax\n\t"
                 "testb $0x44, %%ah\n\t"
                 "jnp 2f\n\t"
                 "1: movb $0, %[quiet]\n\t"
                 "jmp 3f\n\t"
                 "2: movb $1, %[quiet]\n\t"
                 "3:"
                 : [quiet] "=&qm"(quiet)
                 : [kick] "r"(kick), [self] "r"(self)
                 : "eax", "cc", "memory", "st", "st(1)");
    if (!quiet) {
        int signedKick;
        int headingStep;
        // 0x0047E9B2..0x0047E9C0: sign-extend to a DWORD before FILD;
        // the original formal is read here, after both preceding helpers.
        asm volatile("movswl %[kick], %%edx\n\t"
                     "movl %%edx, %[integer]\n\t"
                     "fildl %[integer]\n\t"
                     "fmuls %[step]\n\t"
                     "call %c[truncate]"
                     : "=a"(headingStep), [integer] "=m"(signedKick)
                     : [kick] "m"(kick), [step] "m"(actualStep),
                       [truncate] "i"(&::nfs::math::TruncateX87ToInt64)
                     : "ecx", "edx", "cc", "memory", "st", "st(1)",
                       "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");

        // 0x0047E9C5..0x0047E9D1: ADD is between rise FMUL and _ftol.
        // A machine ADD retains the original wrapping DWORD arithmetic.
        int riseTicks = headingStep;
        asm volatile("flds %[z]\n\t"
                     "fmuls " NFS_FIXED_POINT16_SCALE_ASM "\n\t"
                     "addl %%eax, %[heading]\n\t"
                     "call %c[truncate]"
                     : "+a"(riseTicks), [heading] "+&r"(heading)
                     : [z] "m"(gap[2]),
                       [truncate] "i"(&::nfs::math::TruncateX87ToInt64)
                     : "ecx", "edx", "cc", "memory", "st", "st(1)",
                       "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");

        // 0x0047E9D6..0x0047E9FC: PUSH rise makes original [ESP+28]
        // refer to base+24 (gapY), so the magnitude is X*X + Y*Y.
        // Keep a nonvolatile gap pointer valid across _ftol and both PUSHes.
        int tilt = riseTicks;
        asm volatile("flds 0(%[gap])\n\t"
                     "fmuls 0(%[gap])\n\t"
                     "pushl %%eax\n\t"
                     "flds 4(%[gap])\n\t"
                     "fmuls 4(%[gap])\n\t"
                     "faddp %%st, %%st(1)\n\t"
                     "fsqrt\n\t"
                     "fmuls " NFS_FIXED_POINT16_SCALE_ASM "\n\t"
                     "call %c[truncate]" "\n\t"
                     "pushl %%eax\n\t"
                     "call %c[angle]" "\n\t"
                     "addl $8, %%esp"
                     : "+&a"(tilt)
                     : [gap] "r"(gap),
                       [angle] "i"(&::nfs::math::FixATan2_45e0d0), [truncate] "i"(&::nfs::math::TruncateX87ToInt64)
                     : "ecx", "edx", "cc", "memory", "st", "st(1)",
                       "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");

        // 0x0047EA01..0x0047EA18: re-read field92 and true incoming step
        // after the second angle call, then add its low integer result.
        asm volatile("movswl 0x92(%[self]), %%eax\n\t"
                     "movl %%eax, %[integer]\n\t"
                     "fildl %[integer]\n\t"
                     "fmuls %[step]\n\t"
                     "call %c[truncate]" "\n\t"
                     "addl %%eax, %[tilt]"
                     : [tilt] "+&r"(tilt), [integer] "=m"(signedKick)
                     : [self] "r"(self), [step] "m"(actualStep),
                       [truncate] "i"(&::nfs::math::TruncateX87ToInt64)
                     : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
                       "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");

        // 0x0047EA1A. The clamp is on the low sixteen bits read as a whole,
        // and where it bites it replaces the whole register, not the half.
        const unsigned short low = static_cast<unsigned short>(tilt);
        if (low > 0x3ff6u && low < 0x8000u) {
            tilt = 0x3ff6;
        } else if (low < 0xc00au && low >= 0x8000u) {
            tilt = static_cast<int>(0xc00a);
        }

        // 0x0047EA42..0x0047EB15: preserve the three lift paths and all
        // original same-value publications before the five angle calls.
        // The immutable angle words are copied only as integers; each PUSH
        // creates its own slot, which sine/cosine may overwrite independently.
        struct alignas(16) LookScratch {
            unsigned tiltWord;
            unsigned headingWord;
            unsigned liftedZ;
            unsigned savedY;
            float cosineTilt;
        } look;
        look.tiltWord = static_cast<unsigned>(tilt);
        look.headingWord = static_cast<unsigned>(heading);
        asm volatile("movl %[self], %%eax\n\t"
                     "movl " NFS_ASM_AT(bss_0091109C, +0x0, 0x0091109c) ", %%ecx\n\t"
                     "testl %%ecx, %%ecx\n\t"
                     "je 1f\n\t"
                     "flds " NFS_ASM_AT(data_008EDEA8, +0x0, 0x008edea8) "\n\t"
                     "fmuls 0x80(%%eax)\n\t"
                     "fmuls %[step]\n\t"
                     "jmp 3f\n\t"
                     "1: movl " NFS_ASM_AT(bss_00911098, +0x0, 0x00911098) ", %%ecx\n\t"
                     "testl %%ecx, %%ecx\n\t"
                     "je 2f\n\t"
                     "flds " NFS_ASM_AT(data_008EDEA4, +0x0, 0x008edea4) "\n\t"
                     "fmuls 0x80(%%eax)\n\t"
                     "fmuls %[step]\n\t"
                     "jmp 3f\n\t"
                     "2: flds %[step]\n\t"
                     "fmuls 0x80(%%eax)\n\t"
                     "3: flds " NFS_ASM_AT(data_008EE260, +0x0, 0x008ee260) "\n\t"
                     "movl " NFS_ASM_AT(data_008EE264, +0x0, 0x008ee264) ", %%ecx\n\t"
                     "flds " NFS_ASM_AT(data_008EE268, +0x0, 0x008ee268) "\n\t"
                     "movl %%ecx, %%edx\n\t"
                     "fadd %%st(2), %%st\n\t"
                     "pushl 0(%[scratch])\n\t"
                     "movl %%ecx, 12(%[scratch])\n\t"
                     "movl %%edx, " NFS_ASM_AT(data_008EE264, +0x0, 0x008ee264) "\n\t"
                     "fstps 8(%[scratch])\n\t"
                     "movl 8(%[scratch]), %%eax\n\t"
                     "movl %%eax, " NFS_ASM_AT(data_008EE268, +0x0, 0x008ee268) "\n\t"
                     "fstps " NFS_ASM_AT(data_008EE260, +0x0, 0x008ee260) "\n\t"
                     "fstp %%st(0)\n\t"
                     "call %c[cosine]" "\n\t"
                     "pushl 4(%[scratch])\n\t"
                     "fstps 16(%[scratch])\n\t"
                     "call %c[cosine]" "\n\t"
                     "fmuls 16(%[scratch])\n\t"
                     "pushl 0(%[scratch])\n\t"
                     "fmuls " NFS_ASM_AT(sharedFloat20, +0x0, 0x00894b64) "\n\t"
                     "fadds " NFS_ASM_AT(data_008EE260, +0x0, 0x008ee260) "\n\t"
                     "fstps " NFS_ASM_AT(bss_009110E0, +0x0, 0x009110e0) "\n\t"
                     "call %c[cosine]" "\n\t"
                     "pushl 4(%[scratch])\n\t"
                     "fstps 16(%[scratch])\n\t"
                     "call %c[sine]" "\n\t"
                     "fmuls 16(%[scratch])\n\t"
                     "pushl 0(%[scratch])\n\t"
                     "fmuls " NFS_ASM_AT(sharedFloat20, +0x0, 0x00894b64) "\n\t"
                     "fadds " NFS_ASM_AT(data_008EE264, +0x0, 0x008ee264) "\n\t"
                     "fstps " NFS_ASM_AT(bss_009110E4, +0x0, 0x009110e4) "\n\t"
                     "call %c[sine]" "\n\t"
                     "fmuls " NFS_ASM_AT(sharedFloat20, +0x0, 0x00894b64) "\n\t"
                     "addl $20, %%esp\n\t"
                     "fadds " NFS_ASM_AT(data_008EE268, +0x0, 0x008ee268) "\n\t"
                     "fstps " NFS_ASM_AT(bss_009110E8, +0x0, 0x009110e8)
                     :
                     : [self] "m"(self), [step] "m"(actualStep),
                       [scratch] "r"(&look),
                       [sine] "i"(&::nfs::math::SineOfPackedAngle), [cosine] "i"(&::nfs::math::CosineOfPackedAngle)
                     : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
                       "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    }

    state.heading=heading;
}

__attribute__((noipa,optimize("no-omit-frame-pointer")))
void InputDrivenCameraMover::TranslateFromRenderer(FrameState& state,const volatile float& actualStep) {
    auto* const self=this;
    // 0x0047EB1B..0x0047EBD5: capture the boost words between the two
    // gate loads, and use that snapshot for this field84 path.
    unsigned boostA;
    unsigned boostB;
    unsigned char firstDriftActive;
    asm volatile("flds " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
                 "movl " NFS_ASM_AT(bss_0091109C, +0x0, 0x0091109c) ", %%ecx\n\t"
                 "flds %[field]\n\t"
                 "movl " NFS_ASM_AT(bss_00911098, +0x0, 0x00911098) ", %%edx\n\t"
                 "fucompp\n\t"
                 "fnstsw %%ax\n\t"
                 "testb $0x44, %%ah\n\t"
                 "setp %[active]"
                 : "=&c"(boostA), "=&d"(boostB),
                   [active] "=&qm"(firstDriftActive)
                 : [field] "m"(planarInput)
                 : "eax", "cc", "memory", "st", "st(1)");
    if (firstDriftActive) {
        float sideways;
        asm volatile("testl %%ecx, %%ecx\n\t"
                     "je 1f\n\t"
                     "flds " NFS_ASM_AT(data_008EDEA8, +0x0, 0x008edea8) "\n\t"
                     "fmuls 0x84(%[self])\n\t"
                     "fmuls %[step]\n\t"
                     "jmp 3f\n\t"
                     "1: testl %%edx, %%edx\n\t"
                     "je 2f\n\t"
                     "flds " NFS_ASM_AT(data_008EDEA4, +0x0, 0x008edea4) "\n\t"
                     "fmuls 0x84(%[self])\n\t"
                     "fmuls %[step]\n\t"
                     "jmp 3f\n\t"
                     "2: flds %[step]\n\t"
                     "fmuls 0x84(%[self])\n\t"
                     "3: movl 0x1c(%[self]), %%eax\n\t"
                     "fld %%st(0)\n\t"
                     "fmuls 0x50(%%eax)\n\t"
                     "addl $0x50, %%eax\n\t"
                     "fxch %%st(1)\n\t"
                     "fmuls 4(%%eax)\n\t"
                     "movl " NFS_ASM_AT(data_008EE268, +0x0, 0x008ee268) ", %%eax\n\t"
                     "movl %%eax, " NFS_ASM_AT(data_008EE268, +0x0, 0x008ee268) "\n\t"
                     "movl " NFS_ASM_AT(bss_009110E8, +0x0, 0x009110e8) ", %%eax\n\t"
                     "fstps %[side]\n\t"
                     "movl %%eax, " NFS_ASM_AT(bss_009110E8, +0x0, 0x009110e8) "\n\t"
                     "flds " NFS_ASM_AT(data_008EE260, +0x0, 0x008ee260) "\n\t"
                     "fadd %%st(1), %%st\n\t"
                     "fstps " NFS_ASM_AT(data_008EE260, +0x0, 0x008ee260) "\n\t"
                     "flds %[side]\n\t"
                     "fadds " NFS_ASM_AT(data_008EE264, +0x0, 0x008ee264) "\n\t"
                     "fstps " NFS_ASM_AT(data_008EE264, +0x0, 0x008ee264) "\n\t"
                     "fadds " NFS_ASM_AT(bss_009110E0, +0x0, 0x009110e0) "\n\t"
                     "fstps " NFS_ASM_AT(bss_009110E0, +0x0, 0x009110e0) "\n\t"
                     "flds %[side]\n\t"
                     "fadds " NFS_ASM_AT(bss_009110E4, +0x0, 0x009110e4) "\n\t"
                     "fstps " NFS_ASM_AT(bss_009110E4, +0x0, 0x009110e4)
                     : [side] "=m"(sideways)
                     : "c"(boostA), "d"(boostB), [self] "r"(self),
                       [step] "m"(actualStep)
                     : "eax", "cc", "memory", "st", "st(1)");
    } else {
        // 0x0047EBDA..0x0047EC8A: the same captured boost words survive
        // the field88 gate; no new global boost reads occur on this path.
        unsigned char secondDriftActive;
        asm volatile("flds " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
                     "flds %[field]\n\t"
                     "fucompp\n\t"
                     "fnstsw %%ax\n\t"
                     "testb $0x44, %%ah\n\t"
                     "setp %[active]"
                     : [active] "=qm"(secondDriftActive)
                     : [field] "m"(axisInput)
                     : "eax", "cc", "memory", "st", "st(1)");
        if (secondDriftActive) {
            float sideways;
            float vertical;
            asm volatile("testl %%ecx, %%ecx\n\t"
                         "je 1f\n\t"
                         "flds " NFS_ASM_AT(data_008EDEA8, +0x0, 0x008edea8) "\n\t"
                         "fmuls %[step]\n\t"
                         "jmp 3f\n\t"
                         "1: testl %%edx, %%edx\n\t"
                         "je 2f\n\t"
                         "flds " NFS_ASM_AT(data_008EDEA4, +0x0, 0x008edea4) "\n\t"
                         "fmuls %[step]\n\t"
                         "jmp 3f\n\t"
                         "2: flds %[step]\n\t"
                         "3: fmuls 0x88(%[self])\n\t"
                         "movl 0x1c(%[self]), %%eax\n\t"
                         "addl $0x50, %%eax\n\t"
                         "fld %%st(0)\n\t"
                         "fmuls 0(%%eax)\n\t"
                         "fld %%st(1)\n\t"
                         "fmuls 4(%%eax)\n\t"
                         "fstps %[side]\n\t"
                         "fxch %%st(1)\n\t"
                         "fmuls 8(%%eax)\n\t"
                         "fstps %[vertical]\n\t"
                         "flds " NFS_ASM_AT(data_008EE260, +0x0, 0x008ee260) "\n\t"
                         "fadd %%st(1), %%st\n\t"
                         "fstps " NFS_ASM_AT(data_008EE260, +0x0, 0x008ee260) "\n\t"
                         "flds %[side]\n\t"
                         "fadds " NFS_ASM_AT(data_008EE264, +0x0, 0x008ee264) "\n\t"
                         "fstps " NFS_ASM_AT(data_008EE264, +0x0, 0x008ee264) "\n\t"
                         "flds %[vertical]\n\t"
                         "fadds " NFS_ASM_AT(data_008EE268, +0x0, 0x008ee268) "\n\t"
                         "fstps " NFS_ASM_AT(data_008EE268, +0x0, 0x008ee268) "\n\t"
                         "fadds " NFS_ASM_AT(bss_009110E0, +0x0, 0x009110e0) "\n\t"
                         "fstps " NFS_ASM_AT(bss_009110E0, +0x0, 0x009110e0) "\n\t"
                         "flds %[side]\n\t"
                         "fadds " NFS_ASM_AT(bss_009110E4, +0x0, 0x009110e4) "\n\t"
                         "fstps " NFS_ASM_AT(bss_009110E4, +0x0, 0x009110e4) "\n\t"
                         "flds %[vertical]\n\t"
                         "fadds " NFS_ASM_AT(bss_009110E8, +0x0, 0x009110e8) "\n\t"
                         "fstps " NFS_ASM_AT(bss_009110E8, +0x0, 0x009110e8)
                         : [side] "=m"(sideways), [vertical] "=m"(vertical)
                         : "c"(boostA), "d"(boostB), [self] "r"(self),
                           [step] "m"(actualStep)
                         : "eax", "cc", "memory", "st", "st(1)", "st(2)");
        }
    }

    state.boostA=boostA;
    state.boostB=boostB;
}

__attribute__((noipa,optimize("no-omit-frame-pointer")))
void InputDrivenCameraMover::TranslateQuarterTurn(FrameState& state,const volatile float& actualStep) {
    auto* const self=this;
    const unsigned boostA=state.boostA,boostB=state.boostB;
    const int heading=state.heading;
    // 0x0047EC90..0x0047ED41: keep the original quarter-turn gate,
    // two outgoing angle slots, two DWORD roundings and raw Z publications.
    unsigned char quarterActive;
    asm volatile("flds " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
                 "flds %[field]\n\t"
                 "fucompp\n\t"
                 "fnstsw %%ax\n\t"
                 "testb $0x44, %%ah\n\t"
                 "setp %[active]"
                 : [active] "=qm"(quarterActive)
                 : [field] "m"(quarterInput)
                 : "eax", "cc", "memory", "st", "st(1)");
    if (quarterActive) {
        struct alignas(16) QuarterScratch {
            unsigned angleWord;
            float gain;
            float across;
        } quarter;
        quarter.angleWord = static_cast<unsigned>(heading);
        asm volatile("movl %[boostA], %%ecx\n\t"
                     "movl %[boostB], %%edx\n\t"
                     "testl %%ecx, %%ecx\n\t"
                     "je 1f\n\t"
                     "flds " NFS_ASM_AT(data_008EDEA8, +0x0, 0x008edea8) "\n\t"
                     "fmuls %[step]\n\t"
                     "jmp 3f\n\t"
                     "1: testl %%edx, %%edx\n\t"
                     "je 2f\n\t"
                     "flds " NFS_ASM_AT(data_008EDEA4, +0x0, 0x008edea4) "\n\t"
                     "fmuls %[step]\n\t"
                     "jmp 3f\n\t"
                     "2: flds %[step]\n\t"
                     "3: fmuls 0x8c(%[self])\n\t"
                     "movl 0(%[scratch]), %%eax\n\t"
                     "leal 0x4000(%%eax), %%eax\n\t"
                     "movl %%eax, 0(%[scratch])\n\t"
                     "pushl %%eax\n\t"
                     "fstps 4(%[scratch])\n\t"
                     "call %c[sine]" "\n\t"
                     "fmuls 4(%[scratch])\n\t"
                     "pushl 0(%[scratch])\n\t"
                     "fstps 8(%[scratch])\n\t"
                     "call %c[cosine]" "\n\t"
                     "fmuls 4(%[scratch])\n\t"
                     "movl " NFS_ASM_AT(data_008EE268, +0x0, 0x008ee268) ", %%ecx\n\t"
                     "flds " NFS_ASM_AT(data_008EE260, +0x0, 0x008ee260) "\n\t"
                     "movl " NFS_ASM_AT(bss_009110E8, +0x0, 0x009110e8) ", %%edx\n\t"
                     "addl $8, %%esp\n\t"
                     "fadd %%st(1), %%st\n\t"
                     "movl %%ecx, " NFS_ASM_AT(data_008EE268, +0x0, 0x008ee268) "\n\t"
                     "movl %%edx, " NFS_ASM_AT(bss_009110E8, +0x0, 0x009110e8) "\n\t"
                     "fstps " NFS_ASM_AT(data_008EE260, +0x0, 0x008ee260) "\n\t"
                     "flds 8(%[scratch])\n\t"
                     "fadds " NFS_ASM_AT(data_008EE264, +0x0, 0x008ee264) "\n\t"
                     "fstps " NFS_ASM_AT(data_008EE264, +0x0, 0x008ee264) "\n\t"
                     "fadds " NFS_ASM_AT(bss_009110E0, +0x0, 0x009110e0) "\n\t"
                     "fstps " NFS_ASM_AT(bss_009110E0, +0x0, 0x009110e0) "\n\t"
                     "flds 8(%[scratch])\n\t"
                     "fadds " NFS_ASM_AT(bss_009110E4, +0x0, 0x009110e4) "\n\t"
                     "fstps " NFS_ASM_AT(bss_009110E4, +0x0, 0x009110e4)
                     :
                     : [boostA] "m"(boostA), [boostB] "m"(boostB),
                       [self] "r"(self), [step] "m"(actualStep),
                       [scratch] "r"(&quarter),
                       [sine] "i"(&::nfs::math::SineOfPackedAngle), [cosine] "i"(&::nfs::math::CosineOfPackedAngle)
                     : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
                       "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    }

}

__attribute__((noipa,optimize("no-omit-frame-pointer")))
void InputDrivenCameraMover::BuildAndSubmit(const volatile float& actualStep) {
    struct alignas(16) Submission {
        float aim[4],frame[16];
        const volatile float* actualStep;
    } state;
    static_assert(offsetof(Submission,frame)==0x10);
    static_assert(offsetof(Submission,actualStep)==0x50);
    state.actualStep=&actualStep;
    // Native47ED47..47ED9A retains both cdecl packets until the quiet read.
    // The original step is read only after both frame helpers and the lens.
    asm volatile(
        "pushl $0\n\t"
        "pushl $" NFS_ASM_AT(bss_009110E0, +0x0, 0x009110e0) "\n\t"
        "leal 0(%[state]),%%eax\n\t"
        "pushl $" NFS_ASM_AT(data_008EE260, +0x0, 0x008ee260) "\n\t"
        "pushl %%eax\n\t"
        "call %c[aim]\n\t"
        "leal 0(%[state]),%%ecx\n\t"
        "pushl %%ecx\n\t"
        "pushl $" NFS_ASM_AT(bss_009110E0, +0x0, 0x009110e0) "\n\t"
        "leal 0x10(%[state]),%%edx\n\t"
        "pushl $" NFS_ASM_AT(data_008EE260, +0x0, 0x008ee260) "\n\t"
        "pushl %%edx\n\t"
        "call %c[lookAt]\n\t"
        "movl " NFS_ASM_AT(viewStatePublicationGate, +0x0, 0x00911020) ",%%eax\n\t"
        "addl $32,%%esp\n\t"
        "testl %%eax,%%eax\n\t"
        "jne 1f\n\t"
        "movl 0x1c(%[self]),%%eax\n\t"
        "movw $0x32dc,0xc4(%%eax)\n\t"
        "1: movl 0x50(%[state]),%%ecx\n\t"
        "movl (%%ecx),%%ecx\n\t"
        "pushl %%ecx\n\t"
        "movl 0x1c(%[self]),%%ecx\n\t"
        "leal 0x10(%[state]),%%edx\n\t"
        "pushl %%edx\n\t"
        "call %c[submit]"
        : : [self] "r"(this),[state] "D"(&state),
          [aim] "i"(&CameraAimFrame::TurnForwardEntry),[lookAt] "i"(&math::BuildLookAtMatrix),
          [submit] "i"(&math::PublishFrameDeltas_4700d0)
        : "eax","ecx","edx","cc","memory","st","st(1)",
          "st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
void InputDrivenCameraMover::UpdateArgument(const volatile float& actualStep) {
    FrameState state;
    RefreshDrift();
    ApplyPendingPositions();
    ApplyInputs();
    ReadHeading(state);
    IntegrateHeadingAndLift(state,actualStep);
    TranslateFromRenderer(state,actualStep);
    TranslateQuarterTurn(state,actualStep);
    BuildAndSubmit(actualStep);
}
void __attribute__((noipa,optimize("no-optimize-sibling-calls"))) NFS_THISCALL
UpdateInputDrivenCameraMover(void* self,float step) {
    static_cast<InputDrivenCameraMover*>(self)->UpdateArgument(step);
}
}  // namespace nfs::camera
NFS_BIND_CODE(0x0047e7b0,nfs::camera::UpdateInputDrivenCameraMover);
NFS_DIAGNOSTIC_CODE(0x0047e7b0,nfs::camera::UpdateInputDrivenCameraMover);
