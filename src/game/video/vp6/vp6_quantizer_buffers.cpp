#include "game/video/vp6/vp6_frame_decoder.h"
#include "game/video/vp6/vp6_frame_storage.h"
#include "core/hook.h"

namespace nfs::video {
void* Alloc_7fc5f5(unsigned size, unsigned flags);
void Free_7fc603(void* block);

namespace {
unsigned short* AlignQuantizerBuffer(void* allocation) {
    return reinterpret_cast<unsigned short*>(
        (reinterpret_cast<unsigned>(allocation) + 31u) & 0xffffffe0u);
}
void ReleaseBuffers(Vp6QuantizerState* state) {
    asm volatile("call %P[release]"
                 :
                 : "S"(state), [release] "i" (&Vp6FrameDecoder::ReleaseQuantizerBuffers)
                 : "eax", "ecx", "edx", "cc", "memory");
}
} // namespace

int Vp6FrameDecoder::PrepareQuantizerBuffersBody(Vp6QuantizerState* self) {
    ReleaseBuffers(self);
    auto* const state = static_cast<volatile Vp6QuantizerState*>(self);
    void* const luma = Alloc_7fc5f5(0xa0u, 0u);
    state->lumaAllocation = luma;
    if (luma != nullptr) {
        state->lumaScales = AlignQuantizerBuffer(luma);
        void* const chroma = Alloc_7fc5f5(0xa0u, 0u);
        state->chromaAllocation = chroma;
        if (chroma != nullptr) {
            state->chromaScales = AlignQuantizerBuffer(chroma);
            return 1;
        }
    }
    ReleaseBuffers(self);
    return 0;
}

// EAX-input 7FD466: save the actual original ESI/EDI homes before helper
// activity, and restore them only after the complete integer reply is ready.
int Vp6FrameDecoder::PrepareQuantizerBuffers() {
    asm volatile(
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-12\n\t"
        "mov %%eax,%%esi\n\tsub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $100,%%esp\n\t.cfi_adjust_cfa_offset -100\n\t"
        "pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret"
        : : [body] "i" (&Vp6FrameDecoder::PrepareQuantizerBuffersBody) : "memory");
}

// ESI-input 7FD429: each block is captured before its conditional free.
// Keep native free packets and POP ECX, ordered read-modify-write clears,
// fresh second capture and late actual S-4 EDI restore. EAX is the complete
// second free reply, or the freshly loaded zero when the second block is null.
unsigned Vp6FrameDecoder::ReleaseQuantizerBuffers() {
    asm volatile(
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-8\n\t"
        "lea %c[lumaRaw](%%esi),%%edi\n\tmov (%%edi),%%eax\n\ttest %%eax,%%eax\n\tjz 1f\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[free]\n\t"
        "pop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t"
        "1: andl $0,(%%edi)\n\tandl $0,%c[lumaView](%%esi)\n\t"
        "lea %c[chromaRaw](%%esi),%%edi\n\tmov (%%edi),%%eax\n\ttest %%eax,%%eax\n\tjz 2f\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[free]\n\t"
        "pop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t"
        "2: andl $0,(%%edi)\n\tandl $0,%c[chromaView](%%esi)\n\t"
        "pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\tret"
        : : [free] "i" (&Free_7fc603),
            [lumaRaw] "i" (offsetof(Vp6QuantizerState, lumaAllocation)),
            [chromaRaw] "i" (offsetof(Vp6QuantizerState, chromaAllocation)),
            [lumaView] "i" (offsetof(Vp6QuantizerState, lumaScales)),
            [chromaView] "i" (offsetof(Vp6QuantizerState, chromaScales)) : "memory");
}
} // namespace nfs::video

NFS_BIND_CODE(0x007fd429, nfs::video::Vp6FrameDecoder::ReleaseQuantizerBuffers);
NFS_DIAGNOSTIC_CODE(0x007fd429, nfs::video::Vp6FrameDecoder::ReleaseQuantizerBuffers);
NFS_BIND_CODE(0x007fd466, nfs::video::Vp6FrameDecoder::PrepareQuantizerBuffers);
NFS_DIAGNOSTIC_CODE(0x007fd466, nfs::video::Vp6FrameDecoder::PrepareQuantizerBuffers);
