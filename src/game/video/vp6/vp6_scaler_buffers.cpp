#include "game/video/vp6/vp6_frame_decoder.h"
#include "game/video/vp6/vp6_scaler_storage.h"
#include "core/hook.h"

namespace nfs::video {
void* Alloc_7fc5f5(unsigned size, unsigned flags);
void Free_7fc603(void* block);
namespace {
unsigned AlignScalerBuffer(void* block) {
    return (reinterpret_cast<unsigned>(block) + 31u) & 0xffffffe0u;
}
unsigned long long ScalerBufferReply(unsigned ready, unsigned nativeEdi) {
    return (static_cast<unsigned long long>(nativeEdi) << 32u) | ready;
}
} // namespace

unsigned Vp6FrameDecoder::ScalerFrameBytes(Vp6ScalerStorage* storage) {
    auto* const state = static_cast<volatile Vp6ScalerStorage*>(storage);
    // Native reads B4, then44, then98 after releasing the previous buffers.
    const unsigned margin = state->horizontalMargin;
    const unsigned height = state->geometryHeader[1];
    const unsigned pitch = state->planePitch;
    const unsigned bytes = (height + margin * 2u) * pitch;
    return ((bytes * 3u) >> 1u) + 32u;
}
unsigned long long Vp6FrameDecoder::ReserveRemainingScalerBuffers(
        Vp6ScalerStorage* storage, void* firstAllocation) {
    auto* const state = static_cast<volatile Vp6ScalerStorage*>(storage);
    state->frameAddress = AlignScalerBuffer(firstAllocation);
    for (unsigned index = 0; index != 2; ++index) {
        void* const block = Alloc_7fc5f5(0x820, 0);
        state->tableAllocations[index] = block;
        if (block == nullptr) return ScalerBufferReply(0, 0x820);
        if (index == 0) state->firstTableAddress = AlignScalerBuffer(block);
        else state->secondTableAddress = AlignScalerBuffer(block);
    }
    // Native replaces held EDI=820 by -32 only after the second table succeeds.
    for (unsigned index = 0; index != 3; ++index) {
        const unsigned count = state->combinedBlockCount;
        const unsigned bytes = index == 2 ? count + 32u : count * 4u + 32u;
        void* const block = Alloc_7fc5f5(bytes, 0);
        state->macroblockAllocations[index] = block;
        if (block == nullptr) return ScalerBufferReply(0, 0xffffffe0u);
        state->macroblockAddresses[index] = AlignScalerBuffer(block);
    }
    return ScalerBufferReply(1, 0xffffffe0u);
}

// Every raw clear precedes the next capture; its aligned clear follows that
// capture. Keep these stages separate across callbacks instead of snapshotting.
unsigned Vp6FrameDecoder::CaptureScalerReleaseStage(Vp6ScalerStorage* storage,
                                                    unsigned stage) {
    auto* const state = static_cast<volatile Vp6ScalerStorage*>(storage);
    void* block;
    switch (stage) {
    case 1:
        state->frameAllocation = nullptr;
        block = state->tableAllocations[0];
        state->frameAddress = 0;
        break;
    case 2:
        state->tableAllocations[0] = nullptr;
        block = state->tableAllocations[1];
        state->firstTableAddress = 0;
        break;
    case 3:
        state->tableAllocations[1] = nullptr;
        block = state->macroblockAllocations[0];
        state->secondTableAddress = 0;
        break;
    case 4:
        state->macroblockAllocations[0] = nullptr;
        block = state->macroblockAllocations[1];
        state->macroblockAddresses[0] = 0;
        break;
    default: // The raw driver supplies stage5 after stages1..4.
        state->macroblockAllocations[1] = nullptr;
        block = state->macroblockAllocations[2];
        state->macroblockAddresses[1] = 0;
        break;
    }
    return reinterpret_cast<unsigned>(block);
}
void Vp6FrameDecoder::FinishScalerRelease(Vp6ScalerStorage* storage) {
    auto* const state = static_cast<volatile Vp6ScalerStorage*>(storage);
    state->macroblockAllocations[2] = nullptr;
    state->macroblockAddresses[2] = 0;
}

// 7FC779: first B8 capture precedes actual saved EDI. Stage helpers fully
// unwind before each native S-14 Free packet. Preserve the final full EAX
// (last-null0 or physical Free reply) through final clears and late POPs.
unsigned Vp6FrameDecoder::ReleaseScalerBuffers(Vp6ScalerStorage*) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "push %%ebx\n\t.cfi_offset 3,-12\n\tpush %%esi\n\t.cfi_offset 6,-16\n\t"
        "mov 8(%%ebp),%%esi\n\tlea %c[frame](%%esi),%%ebx\n\tmov (%%ebx),%%eax\n\t"
        "push %%edi\n\t.cfi_offset 7,-20\n\txor %%edi,%%edi\n\t"
        "test %%eax,%%eax\n\tjz 1f\n\tpush %%eax\n\tcall %P[free]\n\tpop %%ecx\n\t"
        "1: mov $1,%%ebx\n\t"
        "2: sub $96,%%esp\n\tpush %%ebx\n\tpush %%esi\n\tcall %P[capture]\n\tadd $104,%%esp\n\t"
        "test %%eax,%%eax\n\tjz 3f\n\tpush %%eax\n\tcall %P[free]\n\tpop %%ecx\n\t"
        "3: inc %%ebx\n\tcmp $6,%%ebx\n\tjne 2b\n\t"
        "sub $100,%%esp\n\tmov %%eax,(%%esp)\n\tpush %%esi\n\tcall %P[finish]\n\t"
        "add $4,%%esp\n\tmov (%%esp),%%eax\n\tadd $100,%%esp\n\t"
        "pop %%edi\n\t.cfi_restore 7\n\tpop %%esi\n\t.cfi_restore 6\n\t"
        "pop %%ebx\n\t.cfi_restore 3\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [frame] "i" (offsetof(Vp6ScalerStorage, frameAllocation)),
            [free] "i" (&Free_7fc603),
            [capture] "i" (&Vp6FrameDecoder::CaptureScalerReleaseStage),
            [finish] "i" (&Vp6FrameDecoder::FinishScalerRelease) : "memory");
}

// 7FC81C: keep the initial Release argument through the first Alloc packet.
// The size helper fully unwinds before flags/size are published. Saved EDI
// exists only after first success; the worker transports its native value
// for failure cleanup before the actual late saved-home POP.
int Vp6FrameDecoder::ReserveScalerBuffers(Vp6ScalerStorage*) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "push %%ebx\n\t.cfi_offset 3,-12\n\tpush %%esi\n\t.cfi_offset 6,-16\n\t"
        "mov 8(%%ebp),%%esi\n\tpush %%esi\n\tcall %P[release]\n\t"
        "sub $96,%%esp\n\tpush %%esi\n\tcall %P[bytes]\n\tadd $100,%%esp\n\t"
        "xor %%ebx,%%ebx\n\tpush %%ebx\n\tpush %%eax\n\tcall %P[allocate]\n\tadd $12,%%esp\n\t"
        "test %%eax,%%eax\n\tmov %%eax,%c[frame](%%esi)\n\tjnz 1f\n\t"
        "push %%esi\n\tcall %P[release]\n\tpop %%ecx\n\txor %%eax,%%eax\n\tjmp 3f\n\t"
        "1: push %%edi\n\t.cfi_offset 7,-20\n\tmov $0x820,%%edi\n\t"
        "sub $96,%%esp\n\tpush %%eax\n\tpush %%esi\n\tcall %P[remaining]\n\tadd $104,%%esp\n\t"
        "mov %%edx,%%edi\n\ttest %%eax,%%eax\n\tjnz 2f\n\t"
        "push %%esi\n\tcall %P[release]\n\tpop %%ecx\n\txor %%eax,%%eax\n\t"
        "2: pop %%edi\n\t.cfi_restore 7\n\t"
        "3: pop %%esi\n\t.cfi_restore 6\n\tpop %%ebx\n\t.cfi_restore 3\n\t"
        "pop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [frame] "i" (offsetof(Vp6ScalerStorage, frameAllocation)),
            [release] "i" (&Vp6FrameDecoder::ReleaseScalerBuffers),
            [bytes] "i" (&Vp6FrameDecoder::ScalerFrameBytes),
            [allocate] "i" (&Alloc_7fc5f5),
            [remaining] "i" (&Vp6FrameDecoder::ReserveRemainingScalerBuffers)
        : "memory");
}
} // namespace nfs::video

NFS_BIND_CODE(0x007fc779, nfs::video::Vp6FrameDecoder::ReleaseScalerBuffers);
NFS_DIAGNOSTIC_CODE(0x007fc779, nfs::video::Vp6FrameDecoder::ReleaseScalerBuffers);
NFS_BIND_CODE(0x007fc81c, nfs::video::Vp6FrameDecoder::ReserveScalerBuffers);
NFS_DIAGNOSTIC_CODE(0x007fc81c, nfs::video::Vp6FrameDecoder::ReserveScalerBuffers);
