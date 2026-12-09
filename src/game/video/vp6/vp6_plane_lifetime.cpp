#include "game/video/vp6/vp6_frame_decoder.h"
#include "game/video/vp6/vp6_frame_storage.h"
#include "core/hook.h"

namespace nfs::video {
void Free_7fc603(void* block);

// Each capture follows the preceding Free callback. Do not snapshot all four
// allocation slots together: a callback may replace a later allocation.
unsigned Vp6FrameDecoder::CaptureNextFramePlane(Vp6FrameStorage* storage,
                                                unsigned index) {
    auto* const state = static_cast<volatile Vp6FrameStorage*>(storage);
    void* const block = index < 3 ? state->planes[index].allocation
                                 : state->auxiliaryPlane.allocation;
    return reinterpret_cast<unsigned>(block);
}

// Native clears all three raw pointers before their aligned copies, then the
// auxiliary raw pointer. Its aligned address at25C is intentionally retained.
void Vp6FrameDecoder::ClearReleasedFramePlanes(Vp6FrameStorage* storage) {
    auto* const state = static_cast<volatile Vp6FrameStorage*>(storage);
    state->planes[0].allocation = nullptr;
    state->planes[1].allocation = nullptr;
    state->planes[2].allocation = nullptr;
    state->planes[0].alignedAddress = 0;
    state->planes[1].alignedAddress = 0;
    state->planes[2].alignedAddress = 0;
    state->auxiliaryPlane.allocation = nullptr;
}

// 7FE183. Hold self from actual S4 and capture the first plane before saved
// EDI is published at S-C. The native Free packet at S-10 is created only
// after each helper has returned. Keep full last-null0 or physical Free EAX
// through the seven stores and the late actual EDI/ESI/EBP POPs.
unsigned Vp6FrameDecoder::ReleaseFramePlanes(Vp6FrameStorage*) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "push %%esi\n\t.cfi_offset 6,-12\n\tmov 8(%%ebp),%%esi\n\t"
        "mov %c[first](%%esi),%%eax\n\tpush %%edi\n\t.cfi_offset 7,-16\n\txor %%edi,%%edi\n\t"
        "test %%eax,%%eax\n\tjz 1f\n\tpush %%eax\n\tcall %P[free]\n\tpop %%ecx\n\t"
        "1: mov $1,%%edi\n\t"
        "2: sub $96,%%esp\n\tpush %%edi\n\tpush %%esi\n\tcall %P[capture]\n\tadd $104,%%esp\n\t"
        "test %%eax,%%eax\n\tjz 3f\n\tpush %%eax\n\tcall %P[free]\n\tpop %%ecx\n\t"
        "3: inc %%edi\n\tcmp $4,%%edi\n\tjne 2b\n\t"
        "sub $100,%%esp\n\tmov %%eax,(%%esp)\n\tpush %%esi\n\tcall %P[clear]\n\t"
        "add $4,%%esp\n\tmov (%%esp),%%eax\n\tadd $100,%%esp\n\t"
        "pop %%edi\n\t.cfi_restore 7\n\tpop %%esi\n\t.cfi_restore 6\n\t"
        "pop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [first] "i" (offsetof(Vp6FrameStorage, planes) +
                         offsetof(Vp6PlaneAllocation, allocation)),
            [free] "i" (&Free_7fc603),
            [capture] "i" (&Vp6FrameDecoder::CaptureNextFramePlane),
            [clear] "i" (&Vp6FrameDecoder::ClearReleasedFramePlanes)
        : "memory");
}
} // namespace nfs::video

NFS_BIND_CODE(0x007fe183, nfs::video::Vp6FrameDecoder::ReleaseFramePlanes);
NFS_DIAGNOSTIC_CODE(0x007fe183, nfs::video::Vp6FrameDecoder::ReleaseFramePlanes);
