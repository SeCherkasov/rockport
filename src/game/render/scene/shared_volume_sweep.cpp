#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/render/scene/frustum.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::straight { void* NFS_THISCALL ClearSixVectors_6c8b60(void* self); }

namespace nfs::render {

alignas(16) constinit Frustum Frustum::sharedWorld_{};

// F is the native 16-byte-aligned ESP after its 64-byte reservation.
struct __attribute__((may_alias)) Frustum::SharedSweepFrame {
    volatile unsigned step[3];
    unsigned unk_0c;
    volatile unsigned box[6];
    unsigned char unk_28[8];
    unsigned char sphere[0x10];
};
struct __attribute__((may_alias)) Frustum::SharedSweepArguments {
    const volatile unsigned* volatile origin;
    const volatile unsigned* volatile reach;
};

namespace {

template<class T> volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}

// Existing accepted provider packets; their algorithms are unchanged.
using BuildSphere = void NFS_THISCALL(void*, const void*);
using SweepSphereReply = unsigned char NFS_THISCALL(void*, void*, const void*);

// Keep all three products wide until their native FSTP32 operations. The
// third product passes through box.z at actual F+18 before its word copy.
unsigned ScaleSharedStep(void* frame) {
    unsigned seed;
    asm volatile(
        "flds %[x]\n\t"
        "fmuls %[scale]\n\t"
        "flds %[y]\n\t"
        "fmuls %[scale]\n\t"
        "flds %[z]\n\t"
        "fmuls %[scale]\n\t"
        "fstps 0x18(%[frame])\n\t"
        "mov 0x18(%[frame]),%%eax\n\t"
        "fxch %%st(1)\n\t"
        "mov %%eax,8(%[frame])\n\t"
        "fstps 0(%[frame])\n\t"
        "fstps 4(%[frame])\n\t"
        : "=&a"(seed)
        : [frame] "r"(frame),
          [x] "m"(*reinterpret_cast<volatile float*>(NFS_AT(bss_00988000))),
          [y] "m"(*reinterpret_cast<volatile float*>(NFS_AT(bss_00988004))),
          [z] "m"(*reinterpret_cast<volatile float*>(NFS_AT(bss_00988008))),
          [scale] "m"(*reinterpret_cast<const float*>(NFS_AT(earlySharedFloatNegativeOne)))
        : "st", "st(1)", "st(2)", "memory");
    return seed;
}

}  // namespace

__attribute__((noipa, force_align_arg_pointer))
unsigned Frustum::SweepSphere(SharedSweepFrame* frame, unsigned seed) {
    auto* const target = ::nfs::CodeAt<SweepSphereReply>(0x006c9570u);
    const void* const step = frame;
    void* const sphere = frame->sphere;
    // The accepted AL provider keeps its semantic return type. Capture the
    // physical full EAX, including its native incoming rounded-z word.
    asm volatile(
        "push %[step]\n\t"
        "push %[sphere]\n\t"
        "mov %[sphere],%%edx\n\t"
        "mov %[world],%%ecx\n\t"
        "call *%[target]\n\t"
        : "+a"(seed)
        : [step] "r"(step), [sphere] "r"(sphere), [target] "r"(target),
          [world] "i"(SharedWorldAddress())
        : "ecx", "edx", "cc", "memory");
    // The provider's RET8 removes both words. Helper CFA is anchored to its
    // retained frame across this packet; root verifies the emitted FDE.
    return seed;
}

__attribute__((noipa, force_align_arg_pointer))
unsigned Frustum::RunSharedSweep(SharedSweepFrame* frame,
                                 SharedSweepArguments* arguments) {
    static_assert(sizeof(SharedSweepFrame) == 0x40);
    static_assert(offsetof(SharedSweepFrame, box) == 0x10);
    static_assert(offsetof(SharedSweepFrame, sphere) == 0x30);
    static_assert(offsetof(SharedSweepArguments, reach) == 4);
    if (Global<void*>(NFS_AT(data_008FAF14)) == nullptr) return 1u;

    const volatile unsigned* const origin = arguments->origin;
    const unsigned x = origin[0];
    const unsigned y = origin[1];
    const unsigned z = origin[2];
    frame->box[2] = z;
    const volatile unsigned* const reach = arguments->reach;
    frame->box[0] = x;
    const unsigned extent = *reach;
    frame->box[1] = y;
    frame->box[3] = extent;
    frame->box[4] = extent;
    frame->box[5] = extent;

    const void* const box = reinterpret_cast<unsigned char*>(frame) + 0x10;
    const int kind = SharedWorld().ClassifyBox(box);
    if (kind == 1 || kind == 2) return 1u;
    ::nfs::CodeAt<BuildSphere>(0x006c85f0u)(frame->sphere, box);
    const unsigned reply = SweepSphere(frame, ScaleSharedStep(frame));
    if (static_cast<unsigned char>(reply) != 0) {
        const unsigned hits = Global<unsigned>(NFS_AT(bss_00982D08));
        Global<unsigned>(NFS_AT(bss_00982D08)) = hits + 1u;
    }
    return reply;
}

unsigned Frustum::SweepSharedBox(const float*, const float*) {
    asm volatile(
        "push %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "and $-16,%%esp\n\t"
        "sub $0x40,%%esp\n\t"
        "mov %%esp,%%eax\n\t"
        "lea 8(%%ebp),%%edx\n\t"
        "push %%edx\n\t"
        "push %%eax\n\t"
        "call %P[run]\n\t"
        "add $8,%%esp\n\t"
        "mov %%ebp,%%esp\n\t"
        ".cfi_def_cfa_register 4\n\t"
        "pop %%ebp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 5\n\t"
        "ret\n\t"
        : : [run] "i"(&Frustum::RunSharedSweep) : "memory");
}

namespace {

void* ClearWorldFrustumVectors() {
    return straight::ClearSixVectors_6c8b60(&Frustum::SharedWorld());
}

}  // namespace

}  // namespace nfs::render

NFS_BIND_CODE(0x006D7A40, nfs::render::Frustum::SweepSharedBox);
NFS_DIAGNOSTIC_CODE(0x006D7A40, nfs::render::Frustum::SweepSharedBox);

NFS_BIND_CODE(0x00888e40, nfs::render::ClearWorldFrustumVectors);
NFS_DIAGNOSTIC_CODE(0x00888e40, nfs::render::ClearWorldFrustumVectors);
