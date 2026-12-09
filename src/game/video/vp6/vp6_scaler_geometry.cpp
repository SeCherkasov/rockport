#include "game/video/vp6/vp6_scaler_storage.h"
#include "core/hook.h"

namespace nfs::video {
Vp6ScalerStorage* Vp6ScalerStorage::DeriveGeometry(Vp6ScalerStorage* storage,
                                                 const unsigned* geometry) {
    using Word = unsigned __attribute__((may_alias));
    auto* const state = static_cast<volatile Vp6ScalerStorage*>(storage);
    auto* const source = reinterpret_cast<const volatile Word*>(geometry);
    // Forward DWORD pairs preserve overlapping source/destination behavior.
    // Each source read precedes its corresponding store, not a header snapshot.
    for (unsigned index = 0; index != 14; ++index) {
        const unsigned word = source[index];
        state->geometryHeader[index] = word;
    }

    // Native captures these four header words in this order before publishing.
    const unsigned width = state->geometryHeader[0];
    const unsigned height = state->geometryHeader[1];
    const unsigned initialChromaPitch = state->geometryHeader[3];
    const unsigned pitch = state->geometryHeader[2];
    const unsigned columns = width >> 3u;
    const unsigned rows = height >> 3u;
    state->blockRows = rows;
    const unsigned blocks = rows * columns;
    state->chromaPitch = initialChromaPitch;
    const unsigned quarterBlocks = blocks >> 2u;
    state->lumaBlockCount = blocks;
    state->combinedBlockCount = blocks + quarterBlocks * 2u;
    state->blockColumns = columns;

    // Every product/addition wraps at 32 bits, with logical right shifts.
    const unsigned margin = (pitch - (columns << 3u)) >> 1u;
    const unsigned luma = (pitch + 1u) * margin;
    state->planePitch = pitch;
    state->lumaOffset = luma;
    const unsigned planeBytes = (height + margin * 2u) * pitch;
    const unsigned firstChromaPitch = state->geometryHeader[3];
    state->chromaBlockCount = quarterBlocks;
    const unsigned halfMargin = margin >> 1u;
    state->firstChromaOffset = (firstChromaPitch + 1u) * halfMargin + planeBytes;
    state->horizontalMargin = margin;
    // Keep the third native +4C read after the +7C/+B4 publications;
    // neither earlier capture replaces this ordered read.
    const unsigned secondChromaPitch = state->geometryHeader[3];
    const unsigned chromaRows = (height >> 1u) + margin;
    state->secondChromaOffset = halfMargin * secondChromaPitch
        + (chromaRows * secondChromaPitch + halfMargin) + planeBytes;
    return storage;
}

// 7FC943. Capture self before saving EBX/ESI and geometry before saving EDI.
// The actual S-14 scratch write and four saved homes remain visible to the
// forward copy. All saved registers are reread only after the publications.
Vp6ScalerStorage* Vp6ScalerStorage::ApplyGeometry(Vp6ScalerStorage*, const unsigned*) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "mov 8(%%ebp),%%eax\n\tpush %%ebx\n\t.cfi_offset 3,-12\n\t"
        "push %%esi\n\t.cfi_offset 6,-16\n\tmov 12(%%ebp),%%esi\n\t"
        "push %%edi\n\t.cfi_offset 7,-20\n\tpush $14\n\tpop %%ecx\n\t"
        "sub $96,%%esp\n\tpush %%esi\n\tpush %%eax\n\t"
        "call %P[derive]\n\tadd $104,%%esp\n\t"
        "pop %%edi\n\t.cfi_restore 7\n\tpop %%esi\n\t.cfi_restore 6\n\t"
        "pop %%ebx\n\t.cfi_restore 3\n\tpop %%ebp\n\t.cfi_restore 5\n\t"
        ".cfi_def_cfa 4,4\n\tret"
        : : [derive] "i" (&Vp6ScalerStorage::DeriveGeometry) : "memory");
}
} // namespace nfs::video

NFS_BIND_CODE(0x007fc943, nfs::video::Vp6ScalerStorage::ApplyGeometry);
NFS_DIAGNOSTIC_CODE(0x007fc943, nfs::video::Vp6ScalerStorage::ApplyGeometry);
