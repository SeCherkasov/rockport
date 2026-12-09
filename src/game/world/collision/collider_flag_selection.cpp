#include "game/world/collision/wcollider.h"
#include "core/hook.h"

// Accepted sphere contracts; their algorithms and KEEP_EDX boundary stay owned
// by math. The point margin is transported here as its original raw word.
namespace nfs::math {
bool NFS_THISCALL SegmentInsideSphere(const void*, const float*);
bool NFS_THISCALL PointInsideShrunkSphere(const void*, const float*, float);
}

namespace nfs::world {
namespace {
using Word = unsigned __attribute__((may_alias));
struct __attribute__((may_alias)) SegmentArguments {
    const float* volatile ends;
};
struct __attribute__((may_alias)) PointArguments {
    const float* volatile point;
    volatile Word margin;
};
static_assert(sizeof(SegmentArguments) == 4);
static_assert(sizeof(PointArguments) == 8);
static_assert(offsetof(PointArguments, margin) == 4);
}

struct WCollider::FlagSelection {
    struct Sample {
        unsigned char armed;
        unsigned wanted;

        unsigned Compose(bool contained) const {
            const unsigned kept = wanted & 0x10u;
            return contained ? kept : kept | (wanted & 0xcu);
        }
    };

    static Sample SampleState(WCollider* owner) {
        // Both native entries read BYTE80 before DWORD88, even when dormant.
        // Keep the complete wanted word across the optional sphere callback.
        const unsigned char armed = static_cast<const volatile WCollider*>(owner)->field_80;
        const unsigned wanted = static_cast<const volatile WCollider*>(owner)->field_88;
        return {armed, wanted};
    }

    // Physical thiscall2 tail: the second stack word is already the exact
    // margin payload. A C++ float-formal read could quiet/round that transport.
    __attribute__((naked)) static bool NFS_THISCALL PointContainedRaw(
        const void*, const float*, unsigned) {
        asm volatile("jmp %P0" : : "i"(&math::PointInsideShrunkSphere) : "memory");
    }

    __attribute__((force_align_arg_pointer))
    static unsigned SelectSegment(WCollider* owner, SegmentArguments* original) {
        const Sample state = SampleState(owner);
        bool contained = false;
        if (state.armed != 0) {
            // The dormant path must not read the original S+4 cell.
            const float* const ends = original->ends;
            contained = math::SegmentInsideSphere(owner, ends);
        }
        return state.Compose(contained);
    }

    __attribute__((force_align_arg_pointer))
    static unsigned SelectPoint(WCollider* owner, PointArguments* original) {
        const Sample state = SampleState(owner);
        bool contained = false;
        if (state.armed != 0) {
            // Native pushes original S+8, then reads/pushes original S+4.
            const unsigned margin = original->margin;
            const float* const point = original->point;
            contained = PointContainedRaw(owner, point, margin);
        }
        return state.Compose(contained);
    }
};

// Keep genuine incoming homes borrowed through the state-sampling gate.
__attribute__((naked)) unsigned NFS_THISCALL WCollider::SelectFlagsForSegment(
    void*, const float*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : "i"(&FlagSelection::SelectSegment) : "memory");
}

__attribute__((naked)) unsigned NFS_THISCALL WCollider::SelectFlagsForPoint(
    void*, const float*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
        : : "i"(&FlagSelection::SelectPoint) : "memory");
}
}  // namespace nfs::world

NFS_BIND_CODE(0x0076c620, nfs::world::WCollider::SelectFlagsForSegment);
NFS_DIAGNOSTIC_CODE(0x0076c620, nfs::world::WCollider::SelectFlagsForSegment);
NFS_BIND_CODE(0x0076c660, nfs::world::WCollider::SelectFlagsForPoint);
NFS_DIAGNOSTIC_CODE(0x0076c660, nfs::world::WCollider::SelectFlagsForPoint);
