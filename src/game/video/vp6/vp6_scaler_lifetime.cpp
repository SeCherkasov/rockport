#include "game/video/vp6/vp6_frame_decoder.h"
#include "game/video/vp6/vp6_scaler_storage.h"
#include "core/hook.h"

namespace nfs::video {
void* Alloc_7fc5f5(unsigned size, unsigned flags);
void Free_7fc603(void* block);

void Vp6FrameDecoder::ClearScalerStorage(Vp6ScalerStorage* scaler) {
    using Word = unsigned __attribute__((may_alias));
    auto* cursor = reinterpret_cast<volatile Word*>(scaler);
    for (unsigned remaining = sizeof(Vp6ScalerStorage) / sizeof(Word);
         remaining != 0; --remaining) {
        *cursor++ = 0;
    }
}

// 7FC9F3. Geometry is captured from actual incoming S4 after allocation and
// before clearing. Its outgoing packet already exists during the clear, so
// aliases into that packet observe the same stores before Layout reads it.
// The C++ clear worker fully returns before the native-depth Layout call.
Vp6ScalerStorage* Vp6FrameDecoder::CreateScaler(const unsigned*) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "push %%esi\n\t.cfi_offset 6,-12\n\t"
        "push $0\n\tpush %[bytes]\n\tcall %P[allocate]\n\t"
        "mov %%eax,%%esi\n\tpop %%ecx\n\txor %%eax,%%eax\n\t"
        "test %%esi,%%esi\n\tpop %%ecx\n\tjz 1f\n\t"
        "push %%edi\n\t.cfi_offset 7,-16\n\t"
        "push 8(%%ebp)\n\tpush %%esi\n\t"
        "sub $96,%%esp\n\tpush %%esi\n\tcall %P[clear]\n\tadd $100,%%esp\n\t"
        "xor %%eax,%%eax\n\txor %%ecx,%%ecx\n\tlea %c[bytes](%%esi),%%edi\n\ttest %%esi,%%esi\n\t"
        "call %P[layout]\n\tpop %%ecx\n\tpop %%ecx\n\t"
        "movl $1,%c[initialized](%%esi)\n\tmov %%esi,%%eax\n\t"
        "pop %%edi\n\t.cfi_restore 7\n\t"
        "1: pop %%esi\n\t.cfi_restore 6\n\tpop %%ebp\n\t"
        ".cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [allocate] "i" (&Alloc_7fc5f5),
            [clear] "i" (&Vp6FrameDecoder::ClearScalerStorage),
            [layout] "i" (&Vp6ScalerStorage::ApplyGeometry),
            [bytes] "i" (sizeof(Vp6ScalerStorage)),
            [initialized] "i" (offsetof(Vp6ScalerStorage, initialized))
        : "memory");
}

// 7FCA30. Hold the first object for Release, then reread the holder for Free.
// Both actual outgoing words remain until the holder clear, followed by the
// two native POP ECX and the late saved ESI/EBP reads. Preserve all Free EAX.
unsigned Vp6FrameDecoder::DestroyScaler(Vp6ScalerStorage**) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "push %%esi\n\t.cfi_offset 6,-12\n\t"
        "mov 8(%%ebp),%%esi\n\tmov (%%esi),%%eax\n\ttest %%eax,%%eax\n\tjz 1f\n\t"
        "push %%eax\n\tcall %P[release]\n\tpush (%%esi)\n\tcall %P[free]\n\t"
        "andl $0,(%%esi)\n\tpop %%ecx\n\tpop %%ecx\n\t"
        "1: pop %%esi\n\t.cfi_restore 6\n\tpop %%ebp\n\t"
        ".cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [release] "i" (&Vp6FrameDecoder::ReleaseScalerBuffers), [free] "i" (&Free_7fc603)
        : "memory");
}
} // namespace nfs::video

NFS_BIND_CODE(0x007fc9f3, nfs::video::Vp6FrameDecoder::CreateScaler);
NFS_DIAGNOSTIC_CODE(0x007fc9f3, nfs::video::Vp6FrameDecoder::CreateScaler);
NFS_BIND_CODE(0x007fca30, nfs::video::Vp6FrameDecoder::DestroyScaler);
NFS_DIAGNOSTIC_CODE(0x007fca30, nfs::video::Vp6FrameDecoder::DestroyScaler);
