#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/time/published_clock_ticks.h"
#include "game/attrib/legacy/sound_collisionevent.h"
#include "game/math/scalar/integer_conversion_x87.h"

#include "core/hook.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {

// Native4AFD78..4AFDBD: each raw first component and each x87 pair have
// different alias/NaN behavior. Later argument words are read between stores.
void Sound_CollisionEvent::PublishConfiguration(
    Sound_CollisionEvent* self, const float* first,
    const volatile unsigned* arguments) {
    asm volatile(
        "flds 4(%%edi)\n\tmov (%%edi),%%eax\n\tflds 8(%%edi)\n\t"
        "mov %%eax,0x10(%%esi)\n\tmov 4(%%ebx),%%eax\n\t"
        "fxch %%st(1)\n\tfstps 0x14(%%esi)\n\tfstps 0x18(%%esi)\n\t"
        "mov (%%eax),%%ecx\n\tflds 4(%%eax)\n\tflds 8(%%eax)\n\t"
        "mov 8(%%ebx),%%eax\n\tmov %%ecx,0x20(%%esi)\n\t"
        "fxch %%st(1)\n\tfstps 0x24(%%esi)\n\tfstps 0x28(%%esi)\n\t"
        "mov (%%eax),%%edx\n\tflds 4(%%eax)\n\tflds 8(%%eax)\n\t"
        "mov 12(%%ebx),%%eax\n\tfxch %%st(1)\n\t"
        "mov %%edx,0x30(%%esi)\n\tfstps 0x34(%%esi)\n\tfstps 0x38(%%esi)\n\t"
        "mov %%eax,0x40(%%esi)"
        : : "S"(self), "D"(first), "b"(arguments)
        : "eax", "ecx", "edx", "memory", "st", "st(1)");
}

// FCOMP, its status masks and every actual scalar re-read are intentional.
// Keep the wide product directly on ST0 at the accepted _ftol boundary.
int Sound_CollisionEvent::ScaleConfiguration(const volatile unsigned*) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\t"
        "mov 8(%%ebp),%%edx\n\tflds 12(%%edx)\n\t"
        "fcomps " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\tfnstsw %%ax\n\t"
        "test $5,%%ah\n\tjp 2f\n\t"
        "flds 12(%%edx)\n\tflds " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
        "fcomps 12(%%edx)\n\tfnstsw %%ax\n\ttest $0x41,%%ah\n\tjne 1f\n\t"
        "fstp %%st(0)\n\tflds " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\tjmp 1f\n\t"
        "2:\n\tflds " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"
        "1:\n\tfmuls " NFS_ASM_AT(sharedSignedByteMaximum, +0x0, 0x00896ab4) "\n\t"
        "call " NFS_ASM_TRUNCATE_X87 "\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : : "cc", "memory");
}

void Sound_CollisionEvent::RefreshConfiguration(const float* first) {
    // The first pointer is held across _ftol; its components are read afresh.
    asm volatile(
        "flds 4(%[first])\n\tflds 8(%[first])\n\tmov (%[first]),%%ecx\n\t"
        "fxch %%st(1)\n\tmov %%ecx,0xa0(%[self])\n\t"
        "fstps 0xa4(%[self])\n\tfstps 0xa8(%[self])"
        : : [self] "r"(this), [first] "r"(first)
        : "ecx", "memory", "st", "st(1)");
    *static_cast<volatile unsigned*>(&field_80) =
        *reinterpret_cast<const volatile unsigned*>(NFS_AT(publishedWorldClockTicks));
}

int Sound_CollisionEvent::ConfigureIncoming(
    Sound_CollisionEvent* self, const volatile unsigned* arguments) {
    const float* const first = reinterpret_cast<const float*>(arguments[0]);
    PublishConfiguration(self, first, arguments);
    const int scaled = ScaleConfiguration(arguments);
    *static_cast<volatile int*>(&self->field_d4) = scaled;
    self->RefreshConfiguration(first);
    return scaled;
}

int Sound_CollisionEvent::Configure(const float* first, const float* second,
                                   const float* third, unsigned scalarBits) {
    volatile unsigned arguments[]{reinterpret_cast<unsigned>(first),
        reinterpret_cast<unsigned>(second), reinterpret_cast<unsigned>(third), scalarBits};
    return ConfigureIncoming(this, arguments);
}

int NFS_THISCALL Sound_CollisionEvent::ConfigureEntry(
    Sound_CollisionEvent*, const float*, const float*, const float*, unsigned) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $8,%%esp\n\t"
        "lea 8(%%ebp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P[incoming]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret $16"
        : : [incoming] "i"(&Sound_CollisionEvent::ConfigureIncoming) : "memory");
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x004AFD70, nfs::attrib::Sound_CollisionEvent::ConfigureEntry);
NFS_DIAGNOSTIC_CODE(0x004AFD70, nfs::attrib::Sound_CollisionEvent::ConfigureEntry);
