#if defined(__i386__)
#include "game/world/collision/wcollisioninstance.h"
#include "core/hook.h"

// Accepted cdecl3 vector operation; its fourth destination word is preserved.
namespace nfs::math {
void CrossProduct_444dc0(const float*, const float*, float*);
}

namespace nfs::world {
namespace {
// This is a borrowed original S+4 address, not a copied output argument.
struct __attribute__((may_alias)) PositionArguments {
    float* volatile output;
};
static_assert(sizeof(PositionArguments) == 4);
}

struct WCollisionInstance::PositionOperation {
    WCollisionInstance* owner;
    PositionArguments& original;
    float* output;

    void PublishXAndHoldOutput() {
        float* heldOutput;
        // Read the genuine output home only after the first multiplication.
        // Each negative dot remains wide until its one FSTPS publication.
        asm volatile("flds 0(%[owner])\n\tfmuls 48(%[owner])\n\t"
                     "movl (%[original]),%[out]\n\tfchs\n\t"
                     "flds 4(%[owner])\n\tfmuls 52(%[owner])\n\t"
                     "fsubrp %%st,%%st(1)\n\t"
                     "flds 8(%[owner])\n\tfmuls 56(%[owner])\n\t"
                     "fsubrp %%st,%%st(1)\n\tfstps 0(%[out])"
            : [out] "=&r"(heldOutput)
            : [owner] "r"(owner), [original] "r"(&original)
            : "memory", "st", "st(1)");
        output = heldOutput;
    }

    void PublishZ() {
        // Native starts Z with translation.x, then multiplies by row2.x.
        // X may alias the matrix, so every operand is read after PublishX.
        asm volatile("flds 48(%[owner])\n\tfmuls 32(%[owner])\n\tfchs\n\t"
                     "flds 36(%[owner])\n\tfmuls 52(%[owner])\n\t"
                     "fsubrp %%st,%%st(1)\n\t"
                     "flds 40(%[owner])\n\tfmuls 56(%[owner])\n\t"
                     "fsubrp %%st,%%st(1)\n\tfstps 8(%[out])"
            : : [owner] "r"(owner), [out] "r"(output)
            : "memory", "st", "st(1)");
    }

    bool NeedsCrossProduct() const {
        // This byte aliases matrix storage and is sampled after X and Z.
        return (static_cast<const volatile WCollisionInstance*>(owner)->field_12 & 3u) != 0;
    }

    __attribute__((force_align_arg_pointer))
    void PublishCrossProductY() {
        // Native reserves four uninitialized words. The accepted operation
        // preserves word 3; only its three published F32 components are used.
        alignas(16) float cross[4];
        const auto* row0 = reinterpret_cast<const float*>(owner);
        const auto* row2 = reinterpret_cast<const float*>(
            reinterpret_cast<const unsigned char*>(owner) + 0x20);
        math::CrossProduct_444dc0(row2, row0, cross);
        // Translation is read afresh after the vector callback, not retained
        // from either earlier dot product. No intermediate F32 dot spill.
        asm volatile("flds 0(%[cross])\n\tfmuls 48(%[owner])\n\tfchs\n\t"
                     "flds 4(%[cross])\n\tfmuls 52(%[owner])\n\t"
                     "fsubrp %%st,%%st(1)\n\t"
                     "flds 8(%[cross])\n\tfmuls 56(%[owner])\n\t"
                     "fsubrp %%st,%%st(1)\n\tfstps 4(%[out])"
            : : [cross] "r"(cross), [owner] "r"(owner), [out] "r"(output)
            : "memory", "st", "st(1)");
    }

    void PublishTranslationY() {
        // Keep FLDS/FCHS/FSTPS, including invalid/NaN quieting effects.
        asm volatile("flds 52(%[owner])\n\tfchs\n\tfstps 4(%[out])"
            : : [owner] "r"(owner), [out] "r"(output)
            : "memory", "st");
    }

    __attribute__((force_align_arg_pointer))
    static void RunIncoming(WCollisionInstance* owner, PositionArguments* original) {
        PositionOperation operation{owner, *original, nullptr};
        operation.PublishXAndHoldOutput();
        operation.PublishZ();
        if (operation.NeedsCrossProduct()) operation.PublishCrossProductY();
        else operation.PublishTranslationY();
    }
};

// The original S+4 home remains borrowed until the native first-dot stage.
__attribute__((naked)) void NFS_THISCALL WCollisionInstance::CalculatePosition(
    void*, float*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : "i"(&PositionOperation::RunIncoming) : "memory");
}
}  // namespace nfs::world

NFS_BIND_CODE(0x00763110, nfs::world::WCollisionInstance::CalculatePosition);
NFS_DIAGNOSTIC_CODE(0x00763110, nfs::world::WCollisionInstance::CalculatePosition);

#else
#include "game/world/collision/wcollisioninstance.h"
#include "game/world/collision/collision_computations.h"
namespace nfs::world {
void WCollisionInstance::CalculatePosition(void* instance,float* output) {
    CalculateCollisionInstancePosition(instance,output);
}
}
#endif
