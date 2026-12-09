#include "game/video/vp6/vp6_frame_decoder.h"
#include "game/video/vp6/vp6_frame_storage.h"
#include "core/hook.h"

namespace nfs::video {
void* Alloc_7fc5f5(unsigned size, unsigned flags);
void Free_7fc603(void* block);
namespace {
unsigned AlignedScratch(void* block) {
    return (reinterpret_cast<unsigned>(block) + 31u) & 0xffffffe0u;
}
} // namespace

// Capture the next allocation before clearing the preceding aligned address.
// Each raw slot is cleared after its Free and before the next capture. The
// exceptional first transition captures the row block before clearing slot0.
unsigned Vp6FrameDecoder::CaptureScratchReleaseStage(Vp6FrameStorage* storage,
                                                     unsigned stage) {
    auto* const state = static_cast<volatile Vp6FrameStorage*>(storage);
    void* block;
    switch (stage) {
    case 1:
        block = state->rowScratchAllocation;
        state->frameScratchAllocation = nullptr;
        state->frameScratchAddress = 0;
        break;
    case 2:
        state->rowScratchAllocation = nullptr;
        block = state->columnScratchAllocations[0];
        state->rowScratchAddress = 0;
        break;
    case 3:
        state->columnScratchAllocations[0] = nullptr;
        block = state->columnScratchAllocations[1];
        state->columnScratchAddresses[0] = 0;
        break;
    case 4:
        state->columnScratchAllocations[1] = nullptr;
        block = state->columnScratchAllocations[2];
        state->columnScratchAddresses[1] = 0;
        break;
    case 5:
        state->columnScratchAllocations[2] = nullptr;
        block = state->macroblockScratchAllocations[0];
        state->columnScratchAddresses[2] = 0;
        break;
    case 6:
        state->macroblockScratchAllocations[0] = nullptr;
        block = state->macroblockScratchAllocations[2];
        state->macroblockScratchAddresses[0] = 0;
        break;
    default: // The raw driver supplies stage7 after stages1..6.
        state->macroblockScratchAllocations[2] = nullptr;
        block = state->macroblockScratchAllocations[1];
        state->macroblockScratchAddresses[2] = 0;
        break;
    }
    return reinterpret_cast<unsigned>(block);
}
void Vp6FrameDecoder::FinishScratchRelease(Vp6FrameStorage* storage) {
    auto* const state = static_cast<volatile Vp6FrameStorage*>(storage);
    state->macroblockScratchAllocations[1] = nullptr;
    state->macroblockScratchAddresses[1] = 0;
}

// The first allocation and its native retained-release packet precede the
// conditional saved EDI. Subsequent sizes read the live counts separately,
// after the preceding allocator callback and raw/aligned publications.
int Vp6FrameDecoder::ReserveRemainingScratch(Vp6FrameStorage* storage,
                                            void* firstAllocation) {
    auto* const state = static_cast<volatile Vp6FrameStorage*>(storage);
    state->frameScratchAddress = AlignedScratch(firstAllocation);
    for (unsigned index = 0; index != 3; ++index) {
        const unsigned columns = state->blockColumns;
        const unsigned count = index == 0 ? columns : columns >> 1u;
        void* const block = Alloc_7fc5f5((count + 10u) << 4u, 0);
        state->columnScratchAllocations[index] = block;
        if (block == nullptr) return 0;
        state->columnScratchAddresses[index] = AlignedScratch(block);
    }
    for (unsigned index = 0; index != 3; ++index) {
        const unsigned count = state->macroblockCount;
        const unsigned bytes = index == 2 ? count * 4u + 32u : count + 32u;
        void* const block = Alloc_7fc5f5(bytes, 0);
        state->macroblockScratchAllocations[index] = block;
        if (block == nullptr) return 0;
        state->macroblockScratchAddresses[index] = AlignedScratch(block);
    }
    const unsigned count = state->frameBlockCount;
    void* const block = Alloc_7fc5f5(count * 4u + 32u, 0);
    state->rowScratchAllocation = block;
    if (block == nullptr) return 0;
    state->rowScratchAddress = AlignedScratch(block);
    return 1;
}

// 7FDF1A. The first block is captured before actual saved EDI. Every Free
// executes at the original S-14 argument cell after a stage helper has fully
// unwound. The final physical Free EAX (or last-null0) survives final clears.
unsigned Vp6FrameDecoder::ReleaseFrameScratch(Vp6FrameStorage*) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "push %%ebx\n\t.cfi_offset 3,-12\n\tpush %%esi\n\t.cfi_offset 6,-16\n\t"
        "mov 8(%%ebp),%%esi\n\tmov (%%esi),%%eax\n\t"
        "push %%edi\n\t.cfi_offset 7,-20\n\txor %%edi,%%edi\n\t"
        "test %%eax,%%eax\n\tjz 1f\n\tpush %%eax\n\tcall %P[free]\n\tpop %%ecx\n\t"
        "1: mov $1,%%ebx\n\t"
        "2: sub $96,%%esp\n\tpush %%ebx\n\tpush %%esi\n\tcall %P[capture]\n\tadd $104,%%esp\n\t"
        "test %%eax,%%eax\n\tjz 3f\n\tpush %%eax\n\tcall %P[free]\n\tpop %%ecx\n\t"
        "3: inc %%ebx\n\tcmp $8,%%ebx\n\tjne 2b\n\t"
        "sub $100,%%esp\n\tmov %%eax,(%%esp)\n\tpush %%esi\n\tcall %P[finish]\n\t"
        "add $4,%%esp\n\tmov (%%esp),%%eax\n\tadd $100,%%esp\n\t"
        "pop %%edi\n\t.cfi_restore 7\n\tpop %%esi\n\t.cfi_restore 6\n\t"
        "pop %%ebx\n\t.cfi_restore 3\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [free] "i" (&Free_7fc603),
            [capture] "i" (&Vp6FrameDecoder::CaptureScratchReleaseStage),
            [finish] "i" (&Vp6FrameDecoder::FinishScratchRelease) : "memory");
}

// 7FDFF9. Keep actual saved EBX/ESI and the initial Release word through the
// first allocator packet. Saved EDI exists only after first-allocation success.
// Failure release runs at the native depth after the C++ stage fully returns.
int Vp6FrameDecoder::ReserveFrameScratch(Vp6FrameStorage*) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "push %%ebx\n\t.cfi_offset 3,-12\n\tpush %%esi\n\t.cfi_offset 6,-16\n\t"
        "mov 8(%%ebp),%%esi\n\tpush %%esi\n\tcall %P[release]\n\t"
        "xor %%ebx,%%ebx\n\tpush %%ebx\n\tpush $0x320\n\tcall %P[allocate]\n\tadd $12,%%esp\n\t"
        "test %%eax,%%eax\n\tmov %%eax,(%%esi)\n\tjnz 1f\n\t"
        "push %%esi\n\tcall %P[release]\n\tpop %%ecx\n\txor %%eax,%%eax\n\tjmp 3f\n\t"
        "1: push %%edi\n\t.cfi_offset 7,-20\n\tmov $-32,%%edi\n\t"
        "sub $96,%%esp\n\tpush %%eax\n\tpush %%esi\n\tcall %P[remaining]\n\tadd $104,%%esp\n\t"
        "test %%eax,%%eax\n\tjnz 2f\n\tpush %%esi\n\tcall %P[release]\n\tpop %%ecx\n\txor %%eax,%%eax\n\t"
        "2: pop %%edi\n\t.cfi_restore 7\n\t"
        "3: pop %%esi\n\t.cfi_restore 6\n\tpop %%ebx\n\t.cfi_restore 3\n\t"
        "pop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [release] "i" (&Vp6FrameDecoder::ReleaseFrameScratch),
            [allocate] "i" (&Alloc_7fc5f5),
            [remaining] "i" (&Vp6FrameDecoder::ReserveRemainingScratch) : "memory");
}
} // namespace nfs::video

NFS_BIND_CODE(0x007fdf1a, nfs::video::Vp6FrameDecoder::ReleaseFrameScratch);
NFS_DIAGNOSTIC_CODE(0x007fdf1a, nfs::video::Vp6FrameDecoder::ReleaseFrameScratch);
NFS_BIND_CODE(0x007fdff9, nfs::video::Vp6FrameDecoder::ReserveFrameScratch);
NFS_DIAGNOSTIC_CODE(0x007fdff9, nfs::video::Vp6FrameDecoder::ReserveFrameScratch);
