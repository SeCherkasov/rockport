#if defined(__x86_64__)
#include "game/audio/vehicle/helicopter_sound.h"
namespace nfs::audio { void SFXCTL_Helicopter::UpdateParams(SFXCTL_Helicopter* self, unsigned) { UpdateHelicopterController(*self); } void SFXCTL_Helicopter::DetachOwner(SFXCTL_Helicopter* self) { self->owner = nullptr; self->frame.active = false; } }
#else
#include "core/original_data/shared/audio_frontend_mixed_scalars.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/vehicle/helicopter_sound.h"
#include "game/math/vectors/spanvector.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void* PickBetterOfTwo_4b0790(void* subject, unsigned char alternate, int* chosen);
}  // namespace nfs::audio
namespace nfs::math {
int ArcSine_45dd10(float sine);
void NormaliseThree(float* result, const float* source);
}  // namespace nfs::math



// 0x004BFA30 -- thiscall, `ret 0x4`; slot 9 of the vtable at 0x00896EA0. The
// single stack argument is never read by the body, and with the callee popping
// its own stack it still has to be declared or every call site is left four
// bytes short.
//
// Nothing happens unless the owner at +0x28 is there and its byte at +0x94
// reads exactly 1. When it does, three of the owner's three-word groups are
// taken over -- +0x30 to self+0x30, +0x00 to self+0x40, +0x40 to self+0x50 --
// and the owner pointer is RE-READ from +0x28 before each of the three, which
// is the original's own shape and not an accident of scheduling.
//
// Then 0x004B0790 is asked for something near the copied place. It answers a
// pointer or nothing; nothing ends the routine. What comes back is used at
// +0x40 of itself, and three numbers are published:
//
//   +0x64  the distance from the copied place to it;
//   +0x60  a level: the owner's +0x70 scaled by 0.002, held to 1.0 above and
//          snapped to 0.5 below 0.25, then multiplied by 1023.0;
//   +0x68  the bearing between the direction to it and the owner's own axis,
//          as a fourteen-bit angle.
//
// FOUR THINGS THAT NOTHING WOULD CATCH.
//
// The x of each copied group is a RAW WORD (`mov eax,[eax+0x30]` and
// `mov [edi],eax` at 0x004BFA5F) while y and z go through the register stack.
// A signalling NaN survives the word and is quieted by the coprocessor, so one
// kind of assignment for all three would differ from the original in the bits
// that say which NaN it is. And each of those words is read back as a float
// further down -- self+0x30 at 0x004BFB23, self+0x40 at 0x004BFB54 -- so the
// stores have to go through StoreWord or GCC is free at -O3 to decide the
// float load cannot have seen the word store.
//
// The level is stored with `fst` at 0x004BFAD6, WITHOUT popping, and both
// comparisons that follow are made against what stayed on the stack. So the
// field holds the rounded number while the two branches ask about the wide
// one, and the multiply below reloads the field -- three different readings of
// one value, which one variable cannot express.
//
// The two comparisons are different shapes and have to be read apart.
// 0x004BFAD0 is `fcom` against 1.0 with `test ah,0x41` and `jne`: the mask
// takes C3 and C0 and the branch asks whether either is set, so the path that
// clamps to 1.0 is the one where both are clear -- strictly greater. An
// unordered compare sets both and does NOT clamp. 0x004BFAEB is `fcomp`
// against 0.25 with `test ah,0x5` and `jp`: that mask takes C0 and C2, whose
// parity puts greater, equal and unordered together, and `jp` sends the triple
// past the store, leaving only "less" to snap to 0.5. Written plainly, `>` and
// `<` leave a NaN on the same side of both, and a NaN keeps the stored value.
//
// `add eax,0x40` at 0x004BFA8E is dead: the next instruction overwrites eax
// with a frame address. It is not transcribed.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x004B0790 answers a pointer or nothing; its third argument is a single word
// it fills in, which this body never reads -- and the original reuses that
// very slot further down for the dot product.
using LookupFn = void*(void* subject, unsigned char alternate, int* chosen);

// 0x0045DD10 answers the whole of eax, and the original keeps only `cx` of
// the difference below.
using ArcSineFn = int(float value);

// 0x0045F490 uses the existing two-pointer normalization boundary.
using NormaliseFn = void(float* result, const float* source);
using Distance3Fn = decltype(::nfs::math::Distance3);

}  // namespace

void SFXCTL_Helicopter::PublishOwnerFrame(void* owner) {
    void* const self = this;
    // Each original owner reload and raw/FP publication is ordered here.
    asm volatile(
        "flds 0x34(%%eax)\n\t"
        "flds 0x38(%%eax)\n\t"
        "movl 0x30(%%eax), %%eax\n\t"
        "movl %%eax, 0x30(%%esi)\n\t"
        "fxch %%st(1)\n\t"
        "fstps 0x34(%%esi)\n\t"
        "fstps 0x38(%%esi)\n\t"
        "movl 0x28(%%esi), %%eax\n\t"
        "flds 4(%%eax)\n\t"
        "movl (%%eax), %%ecx\n\t"
        "flds 8(%%eax)\n\t"
        "movl %%ecx, 0x40(%%esi)\n\t"
        "fxch %%st(1)\n\t"
        "fstps 0x44(%%esi)\n\t"
        "fstps 0x48(%%esi)\n\t"
        "movl 0x28(%%esi), %%eax\n\t"
        "flds 0x44(%%eax)\n\t"
        "movl 0x40(%%eax), %%edx\n\t"
        "flds 0x48(%%eax)\n\t"
        "fxch %%st(1)\n\t"
        "fstps 0x54(%%esi)\n\t"
        "fstps 0x58(%%esi)\n\t"
        "movl %%edx, 0x50(%%esi)"
        : "+a"(owner)
        : "S"(self)
        : "ecx", "edx", "memory", "st", "st(1)");

}

// Original4BFA30: ECX full controller, one unread DWORD, void, RET4.
// Native incoming4 alignment is restored at this entry; no full EAX claim.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL SFXCTL_Helicopter::DetachOwner(SFXCTL_Helicopter* self) {
    self->owner = nullptr;
}

void NFS_THISCALL SFXCTL_Helicopter::UpdateParams(SFXCTL_Helicopter* self, unsigned) {
    auto* const helicopter = self;
    void* owner = helicopter->owner;
    if (owner == nullptr || At<unsigned char>(owner, 0x94) != 1) {
        return;
    }

    helicopter->PublishOwnerFrame(owner);
    struct Frame {
        int chosen;
        float towards[3];
        float direction[3];
        unsigned zWord;
    } frame;
    static_assert(__builtin_offsetof(Frame, towards) == 4);
    static_assert(__builtin_offsetof(Frame, direction) == 16);
    static_assert(__builtin_offsetof(Frame, zWord) == 28);
    float* const place = &helicopter->field_30;
    void* const found = ::nfs::Named<LookupFn>(
        &::nfs::audio::PickBetterOfTwo_4b0790)(place, 0, &frame.chosen);
    if (found == nullptr) {
        return;
    }
    float* const other = &At<float>(found, 0x40);
    const long double distance = ::nfs::Named<Distance3Fn>(
        &::nfs::math::Distance3)(place, other);
    asm volatile("fstps %0" : "=m"(helicopter->field_64)
                 : "t"(distance) : "st", "memory");

    // FST publishes a rounded value, while both gates inspect retained ST0.
    asm volatile(
        "movl 0x28(%%esi), %%ecx\n\t"
        "flds 0x70(%%ecx)\n\t"
        "fmuls " NFS_ASM_AT(sharedNumeric0p002, +0x0, 0x00897188) "\n\t"
        "fcoms " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"
        "fsts 0x60(%%esi)\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\t"
        "jne 1f\n\t"
        "fstp %%st(0)\n\t"
        "movl $0x3f800000, 0x60(%%esi)\n\t"
        "jmp 2f\n"
        "1:\n\t"
        "fcomps " NFS_ASM_AT(sharedFloatQuarter, +0x0, 0x008910f0) "\n\t"
        "fnstsw %%ax\n\t"
        "testb $5, %%ah\n\t"
        "jp 2f\n\t"
        "movl $0x3f000000, 0x60(%%esi)\n"
        "2:\n\t"
        "flds 0x60(%%esi)\n\t"
        "fmuls " NFS_ASM_AT(rdata_00897184, +0x0, 0x00897184) "\n\t"
        "fstps 0x60(%%esi)"
        :
        : "S"(self)
        : "eax", "ecx", "cc", "memory", "st");

    // Z is captured as a word before either X/Y load, then X and Y are
    // exchanged and rounded in the original order before Z is loaded.
    asm volatile(
        "movl 8(%%ebx), %%edx\n\t"
        "flds (%%ebx)\n\t"
        "movl %%edx, 28(%%edi)\n\t"
        "flds 4(%%ebx)\n\t"
        "fxch %%st(1)\n\t"
        "fsubs 0x30(%%esi)\n\t"
        "fstps 4(%%edi)\n\t"
        "fsubs 0x34(%%esi)\n\t"
        "fstps 8(%%edi)\n\t"
        "flds 28(%%edi)\n\t"
        "fsubs 0x38(%%esi)\n\t"
        "fstps 12(%%edi)"
        :
        : "S"(self), "b"(other), "D"(&frame)
        : "edx", "memory", "st", "st(1)");
    ::nfs::Named<NormaliseFn>(&::nfs::math::NormaliseThree)(
        frame.direction, frame.towards);

    unsigned arc, difference, publication;
    // The rounded dot travels as a raw word.  Preserve the final observed
    // EAX/ECX/EDX outputs rather than compiling the angle expression afresh.
    asm volatile(
        "flds 20(%%edi)\n\t"
        "fmuls 0x44(%%esi)\n\t"
        "flds 24(%%edi)\n\t"
        "fmuls 0x48(%%esi)\n\t"
        "faddp %%st, %%st(1)\n\t"
        "flds 16(%%edi)\n\t"
        "fmuls 0x40(%%esi)\n\t"
        "faddp %%st, %%st(1)\n\t"
        "fstps (%%edi)\n\t"
        "movl (%%edi), %%edx\n\t"
        "pushl %%edx\n\t"
        "call %c[arcTarget]\n\t"
        "movl $0x4000, %%ecx\n\t"
        "addl $4, %%esp\n\t"
        "subl %%eax, %%ecx\n\t"
        "movzwl %%cx, %%edx\n\t"
        "shrl $6, %%edx\n\t"
        "movl %%edx, 0x68(%%esi)"
        : "=a"(arc), "=c"(difference), "=d"(publication)
        : "S"(self), "D"(&frame),
          [arcTarget] "i"(::nfs::Named<ArcSineFn>(&::nfs::math::ArcSine_45dd10))
        : "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004bfa30, nfs::audio::SFXCTL_Helicopter::UpdateParams);
NFS_DIAGNOSTIC_CODE(0x004bfa30, nfs::audio::SFXCTL_Helicopter::UpdateParams);
NFS_BIND_CODE(0x004b6860, nfs::audio::SFXCTL_Helicopter::DetachOwner);
NFS_DIAGNOSTIC_CODE(0x004b6860, nfs::audio::SFXCTL_Helicopter::DetachOwner);

#endif
