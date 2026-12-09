#include "game/car/render/heli_render_transform.h"
#include "game/math/transforms/transform.h"
#include "core/hook.h"

namespace nfs::math {
void* eMulVector(void* result, const void* matrix, const void* vector);
}

namespace nfs::car {
void HeliRenderTransform::SubtractOffsetAndSettle(const float* offset) {
    int settledState;
    // Native reads state after the first wide subtraction, before its F32 store.
    asm volatile(
        "flds %[x]\n\t"
        "fsubs %[dx]\n\t"
        "movl %[state], %[settled]\n\t"
        "fstps %[x]\n\t"
        "flds %[y]\n\t"
        "fsubs %[dy]\n\t"
        "fstps %[y]\n\t"
        "flds %[z]\n\t"
        "fsubs %[dz]\n\t"
        "fstps %[z]"
        : [x] "+m"(worldFromModel[12]), [y] "+m"(worldFromModel[13]),
          [z] "+m"(worldFromModel[14]), [settled] "=&r"(settledState)
        : [dx] "m"(offset[0]), [dy] "m"(offset[1]), [dz] "m"(offset[2]),
          [state] "m"(state)
        : "memory", "st");
    if (settledState >= 2) {
        state = 3;
        renderSuppressed = 0;
    }
}

void HeliRenderTransform::PrepareWorldFrame() {
    alignas(16) volatile HeliTransformWord offsetWords[4];
    // Preserve the native physical read order and raw words (including SNaNs).
    const unsigned y = localOffset[1];
    const unsigned z = localOffset[2];
    const unsigned x = localOffset[0];
    offsetWords[1] = y;
    const void* const copiedBasis = basis;
    offsetWords[2] = z;
    offsetWords[0] = x;
    offsetWords[3] = localOffset[3];
    math::CopyMatrix4x4_444fe0(const_cast<float*>(worldFromModel), copiedBasis);

    // The transform uses a new basis load after the copy callback.
    const void* const transformedBasis = basis;
    alignas(16) float offset[4];
    math::eMulVector(offset, transformedBasis,
        const_cast<const HeliTransformWord*>(offsetWords));
    SubtractOffsetAndSettle(offset);
}

void HeliRenderTransform::UpdateIncoming(
    const volatile HeliTransformArguments& incoming) {
    auto* held = this;
    asm volatile("" : "+r"(held) : : "memory");
    if (held->state < 2) return;
    if (held->renderInfo == nullptr) return;
    // The source's fourth word is raw; the caller's short packet proves no name.
    const volatile HeliTransformSource* const source = incoming.source;
    held->sourceWord = source->unk_0c;
    held->PrepareWorldFrame();
}

static void __attribute__((noipa, used)) UpdateTransformArguments(
    HeliRenderTransform* owner, const volatile HeliTransformArguments* incoming) {
    owner->UpdateIncoming(*incoming);
}

void __attribute__((naked)) NFS_THISCALL HeliRenderTransform::Update(
    void*, unsigned, unsigned) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5, -8\n\t"
        "movl %%esp, %%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "leal 8(%%ebp), %%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %P0\n\taddl $8, %%esp\n\tleave\n\t"
        ".cfi_restore 5\n\t.cfi_def_cfa 4, 4\n\tret $8"
        : : "i"(&UpdateTransformArguments) : "memory");
}
}  // namespace nfs::car
NFS_BIND_CODE(0x00739420, nfs::car::HeliRenderTransform::Update);
NFS_DIAGNOSTIC_CODE(0x00739420, nfs::car::HeliRenderTransform::Update);
