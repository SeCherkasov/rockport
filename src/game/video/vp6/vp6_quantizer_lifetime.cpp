#include "game/video/vp6/vp6_frame_decoder.h"
#include "game/video/vp6/vp6_frame_storage.h"
#include "core/hook.h"

namespace nfs::video {
void* Alloc_7fc5f5(unsigned size, unsigned flags);
void Free_7fc603(void* block);

int Vp6FrameDecoder::InitializeQuantizer(Vp6QuantizerState* state) {
    using Word = unsigned __attribute__((may_alias));
    auto* const storage = reinterpret_cast<volatile Word*>(state);
    // This operation owns the complete allocation; the public state view
    // remains a prefix and does not invent fields for its remaining bytes.
    for (unsigned index = 0; index != 0x264; ++index) storage[index] = 0;
    int ready;
    asm volatile("call %P[prepare]"
                 : "=a"(ready)
                 : "0"(state), [prepare] "i" (&Vp6FrameDecoder::PrepareQuantizerBuffers)
                 : "ecx", "edx", "cc", "memory");
    return ready;
}

// 7FD4E5. Original S-8 first holds incoming ECX, then the allocated state.
// Allocation sees the native packet and that actual scratch cell. Conditional
// saved EDI at S-0xc is popped before the failure branch takes &actual S-8.
Vp6QuantizerState* Vp6FrameDecoder::CreateQuantizer() {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tpush %%ecx\n\t"
        "push $0\n\tpush $0x990\n\tcall %P[allocate]\n\t"
        "mov %%eax,%%edx\n\tpop %%ecx\n\txor %%eax,%%eax\n\t"
        "test %%edx,%%edx\n\tpop %%ecx\n\tmov %%edx,-4(%%ebp)\n\tjz 2f\n\t"
        "push %%edi\n\t.cfi_offset 7,-16\n\t"
        "sub $96,%%esp\n\tpush %%edx\n\tcall %P[initialize]\n\tadd $100,%%esp\n\t"
        "test %%eax,%%eax\n\tpop %%edi\n\t.cfi_restore 7\n\tjnz 1f\n\t"
        "lea -4(%%ebp),%%eax\n\tpush %%eax\n\tcall %P[destroy]\n\tpop %%ecx\n\t"
        "1: mov -4(%%ebp),%%eax\n\t"
        "2: mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [allocate] "i" (&Alloc_7fc5f5),
            [initialize] "i" (&Vp6FrameDecoder::InitializeQuantizer),
            [destroy] "i" (&Vp6FrameDecoder::DestroyQuantizer) : "memory");
}

// 7FD4C3. The held first state is an ESI provider argument. After releasing
// its buffers, the holder is read afresh for free. Keep free's complete EAX,
// the actual outgoing POP ECX after AND holder, and all three late saved POPs.
// The initial-null path preserves incoming EAX, as native does.
unsigned Vp6FrameDecoder::DestroyQuantizer(Vp6QuantizerState**) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "push %%esi\n\t.cfi_offset 6,-12\n\tpush %%edi\n\t.cfi_offset 7,-16\n\t"
        "mov 8(%%ebp),%%edi\n\tmov (%%edi),%%esi\n\ttest %%esi,%%esi\n\tjz 1f\n\t"
        "call %P[release]\n\tpush (%%edi)\n\tcall %P[free]\n\tandl $0,(%%edi)\n\tpop %%ecx\n\t"
        "1: pop %%edi\n\t.cfi_restore 7\n\tpop %%esi\n\t.cfi_restore 6\n\t"
        "pop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [release] "i" (&Vp6FrameDecoder::ReleaseQuantizerBuffers),
            [free] "i" (&Free_7fc603) : "memory");
}
} // namespace nfs::video

NFS_BIND_CODE(0x007fd4c3, nfs::video::Vp6FrameDecoder::DestroyQuantizer);
NFS_DIAGNOSTIC_CODE(0x007fd4c3, nfs::video::Vp6FrameDecoder::DestroyQuantizer);
NFS_BIND_CODE(0x007fd4e5, nfs::video::Vp6FrameDecoder::CreateQuantizer);
NFS_DIAGNOSTIC_CODE(0x007fd4e5, nfs::video::Vp6FrameDecoder::CreateQuantizer);
