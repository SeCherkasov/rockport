#include "game/video/vp6/vp6_frame_decoder.h"
#include "game/video/vp6/vp6_frame_storage.h"
#include "core/hook.h"

namespace nfs::video {
void Release_7fb8f9(void* decoder);
void Free_7fc603(void* block);

namespace {
using Word = unsigned __attribute__((may_alias));
// The holder may overlap incoming words or saved register homes. Its value is
// captured again after each child operation, even if a child cleared it.
Vp6FrameStorage* ReadStorage(volatile unsigned* holder) {
    return reinterpret_cast<Vp6FrameStorage*>(*reinterpret_cast<volatile Word*>(holder));
}
Vp6QuantizerState** QuantizerHolder(Vp6FrameStorage* decoder) {
    return reinterpret_cast<Vp6QuantizerState**>(reinterpret_cast<unsigned>(decoder) +
                                   offsetof(Vp6FrameStorage, quantizer));
}
Vp6ScalerStorage** ScalerHolder(Vp6FrameStorage* decoder) {
    return reinterpret_cast<Vp6ScalerStorage**>(reinterpret_cast<unsigned>(decoder) +
                                   offsetof(Vp6FrameStorage, scaler));
}
} // namespace

// Allocation-failure cleanup releases the main decoder state first. The two
// child holder addresses are derived from fresh decoder values in that order.
void Vp6FrameDecoder::DestroyStorageParts(volatile unsigned* holder,
                                         Vp6FrameStorage* initial) {
    Release_7fb8f9(initial);
    DestroyQuantizer(QuantizerHolder(ReadStorage(holder)));
    DestroyScaler(ScalerHolder(ReadStorage(holder)));
}

// Codec teardown releases the auxiliary objects before the frame buffers,
// then runs the common decoder destruction even if a preceding stage cleared
// or replaced the holder. The null guard belongs only to the entry snapshot.
void Vp6FrameDecoder::TeardownStorageParts(volatile unsigned* holder,
                                          Vp6FrameStorage* initial) {
    DestroyQuantizer(QuantizerHolder(initial));
    DestroyScaler(ScalerHolder(ReadStorage(holder)));
    ReleaseFrameScratch(ReadStorage(holder));
    ReleaseFramePlanes(ReadStorage(holder));
    DestroyStorage(reinterpret_cast<Vp6FrameStorage**>(const_cast<unsigned*>(holder)));
}

// 7FBA42: retain the incoming S+4 holder read and original S-4/S-8 saves.
// The helper has completely returned before the final free packet is pushed
// at original S-0xc. Free's full EAX survives the holder AND and late POPs;
// ECX receives the actual outgoing word after the holder publication.
unsigned Vp6FrameDecoder::DestroyStorage(Vp6FrameStorage**) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "push %%esi\n\t.cfi_offset 6,-12\n\t"
        "mov 8(%%ebp),%%esi\n\tmov (%%esi),%%eax\n\ttest %%eax,%%eax\n\tjz 1f\n\t"
        "sub $96,%%esp\n\tpush %%eax\n\tpush %%esi\n\tcall %P[parts]\n\tadd $104,%%esp\n\t"
        "1: push (%%esi)\n\tcall %P[free]\n\tandl $0,(%%esi)\n\tpop %%ecx\n\t"
        "pop %%esi\n\t.cfi_restore 6\n\tpop %%ebp\n\t.cfi_restore 5\n\t"
        ".cfi_def_cfa 4,4\n\tret"
        : : [parts] "i" (&Vp6FrameDecoder::DestroyStorageParts),
            [free] "i" (&Free_7fc603) : "memory");
}

// 7FC574: the initial head is held before helper activity. EAX is set to the
// complete integer one before reading the original saved ESI/EBP cells.
int Vp6FrameDecoder::TeardownStorage(Vp6FrameStorage**) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "push %%esi\n\t.cfi_offset 6,-12\n\t"
        "mov 8(%%ebp),%%esi\n\tmov (%%esi),%%eax\n\ttest %%eax,%%eax\n\tjz 1f\n\t"
        "sub $96,%%esp\n\tpush %%eax\n\tpush %%esi\n\tcall %P[parts]\n\tadd $104,%%esp\n\t"
        "1: xor %%eax,%%eax\n\tinc %%eax\n\t"
        "pop %%esi\n\t.cfi_restore 6\n\tpop %%ebp\n\t.cfi_restore 5\n\t"
        ".cfi_def_cfa 4,4\n\tret"
        : : [parts] "i" (&Vp6FrameDecoder::TeardownStorageParts) : "memory");
}
} // namespace nfs::video

NFS_BIND_CODE(0x007fba42, nfs::video::Vp6FrameDecoder::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x007fba42, nfs::video::Vp6FrameDecoder::DestroyStorage);
NFS_BIND_CODE(0x007fc574, nfs::video::Vp6FrameDecoder::TeardownStorage);
NFS_DIAGNOSTIC_CODE(0x007fc574, nfs::video::Vp6FrameDecoder::TeardownStorage);
