#include "game/video/vp6/vp6_frame_decoder.h"
#include "game/video/vp6/vp6_frame_storage.h"
#include "game/video/vp6/vp6_scaler_storage.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"

#include <cstdint>

namespace nfs::video {
void* Create_7fba80();
void Configure_7fbca3(void* self, unsigned selector, unsigned value);
void* Alloc_7fc5f5(unsigned size, unsigned flags);
void SetEights_7fe486(void* decoder);

namespace {
using Word = unsigned __attribute__((may_alias));
struct __attribute__((may_alias)) ConfigureFrame {
    unsigned savedEdi;
    unsigned savedEsi;
    unsigned savedEbx;
    unsigned paddedFrameBytes; // Original S-0xc, not a private C++ temporary.
    unsigned quarterBytes;     // Original S-8.
    unsigned savedEbp;
    unsigned returnAddress;
    unsigned decoderOrWork;    // Original incoming S+4, overwritten twice.
};
struct __attribute__((may_alias)) TakeFrame {
    unsigned savedEdi, savedEsi, savedEbp, returnAddress;
    Vp6FrameStorage* decoder;
    unsigned baseBytes;
};
struct __attribute__((may_alias)) CreateFrame {
    unsigned savedEsi, savedEbp, returnAddress;
    unsigned holderAddress;
    unsigned width;
    unsigned height;
};
static_assert(offsetof(ConfigureFrame, paddedFrameBytes) == 12);
static_assert(offsetof(ConfigureFrame, quarterBytes) == 16);
static_assert(offsetof(ConfigureFrame, decoderOrWork) == 28);
static_assert(offsetof(TakeFrame, baseBytes) == 20);
static_assert(offsetof(CreateFrame, width) == 16);
static_assert(offsetof(CreateFrame, height) == 20);
struct __attribute__((may_alias)) NeighborDelta {
    std::int32_t row;
    std::int32_t column;
};
static_assert(sizeof(NeighborDelta) == 8);

constexpr unsigned kNeighborDeltaCount = 12;
// Relative positions in the decoder's padded macroblock grid.
constexpr NeighborDelta kNeighborDeltas[kNeighborDeltaCount] = {
    {-1, 0}, {0, -1}, {-1, -1}, {-1, 1},
    {-2, 0}, {0, -2}, {-1, -2}, {-2, -1},
    {-2, 1}, {-1, 2}, {-2, -2}, {-2, 2},
};

unsigned AlignPlane(void* allocation) {
    return (reinterpret_cast<unsigned>(allocation) + 31u) & 0xffffffe0u;
}
Vp6FrameStorage* HeldDecoder(volatile Word* holder) {
    return reinterpret_cast<Vp6FrameStorage*>(*holder);
}
const unsigned* GeometryWords(Vp6FrameStorage* self) {
    return reinterpret_cast<const unsigned*>(&self->geometry);
}
} // namespace

int Vp6FrameDecoder::AllocateFramePlanesIncoming(Vp6FrameStorage* self,
        volatile unsigned* incoming) {
    auto* const frame = reinterpret_cast<volatile TakeFrame*>(incoming);
    ReleaseFramePlanes(self);
    // The first release can change the actual incoming base cell. Subsequent
    // allocations retain the base, but reread pitch after every publication.
    auto* const state = static_cast<volatile Vp6FrameStorage*>(self);
    const unsigned firstPitch = state->geometry.pitch;
    const unsigned base = frame->baseBytes;
    for (unsigned index = 0; index != 3; ++index) {
        const unsigned pitch = index == 0 ? firstPitch : state->geometry.pitch;
        void* const allocation = Alloc_7fc5f5(base + pitch + 32u, 0);
        state->planes[index].allocation = allocation;
        if (allocation == nullptr) {
            ReleaseFramePlanes(self);
            return 0;
        }
        state->planes[index].alignedAddress = AlignPlane(allocation);
    }
    return 1;
}

void Vp6FrameDecoder::DeriveFrameGeometry(Vp6FrameStorage* self,
                                         volatile unsigned* incoming) {
    auto* const frame = reinterpret_cast<volatile ConfigureFrame*>(incoming);
    auto* const state = static_cast<volatile Vp6FrameStorage*>(self);
    const unsigned width = state->geometry.width;
    const unsigned height = state->geometry.height;
    const unsigned area = width * height;
    const unsigned quarter = area >> 2;
    frame->quarterBytes = quarter;
    state->chromaBytes = quarter;
    const unsigned columns = width / state->blockWidth;
    const unsigned previousFirst = state->firstOffset;
    state->firstOffset = previousFirst & 0u;
    state->lumaBytes = area;
    state->secondOffset = area;
    frame->decoderOrWork = columns;
    state->blockColumns = columns;
    const unsigned rows = height / state->blockHeight;
    state->blockRows = rows;
    const unsigned cells = rows * frame->decoderOrWork;
    state->lumaBlockCount = cells;
    state->chromaBlockCount = cells >> 2;
    state->frameBlockCount = (cells * 3u) >> 1;
    const unsigned pitch = width + 96u;
    state->geometry.pitch = pitch;
    state->geometry.chromaPitch = static_cast<int>(pitch) / 2;
    const unsigned padded = (height + 96u) * (width + 96u);
    const unsigned paddedQuarter = padded >> 2;
    frame->decoderOrWork = paddedQuarter;
    state->paddedChromaBytes = paddedQuarter;
    frame->paddedFrameBytes = padded + paddedQuarter * 2u;
    const unsigned third = frame->quarterBytes + area;
    state->paddedLumaBytes = padded;
    state->paddedSecondOffset = padded;
    state->thirdOffset = third;
    const unsigned paddedThird = frame->decoderOrWork + padded;
    state->paddedFirstOffset = 0;
    state->paddedThirdOffset = paddedThird;
    const unsigned down = (height >> 4) + unsigned((height & 15u) != 0) + 6u;
    state->macroblockRows = down;
    const unsigned across = (width >> 4) + unsigned((width & 15u) != 0) + 6u;
    state->macroblockColumns = across;
    state->macroblockCount = across * down;
}

void Vp6FrameDecoder::BuildNeighborOffsets(Vp6FrameStorage* self) {
    auto* const state = static_cast<volatile Vp6FrameStorage*>(self);
    const volatile NeighborDelta* const pairs = kNeighborDeltas;
    for (unsigned index = 0; index != kNeighborDeltaCount; ++index) {
        const unsigned row = static_cast<unsigned>(pairs[index].row);
        const unsigned columns = state->macroblockColumns;
        const unsigned column = static_cast<unsigned>(pairs[index].column);
        // Both multiply and addition retain their low 32 bits, including
        // negative displacement words in the native table.
        state->neighborOffsets[index] = row * columns + column;
    }
}

void Vp6FrameDecoder::AllocateDisplayPlane(Vp6FrameStorage* self) {
    auto* const state = static_cast<volatile Vp6FrameStorage*>(self);
    if (state->displayAlignedAddress != 0) return;
    const unsigned width = state->displayWidth;
    if (width == 0) return;
    const unsigned codedWidth = state->geometry.width;
    if (codedWidth == width) {
        unsigned codedHeight = state->geometry.height;
        asm volatile("" : "+r"(codedHeight) : : "memory");
        const unsigned displayHeight = state->displayHeight;
        if (codedHeight == displayHeight) return;
    }
    const unsigned height = state->displayHeight;
    const unsigned bytes = (((height + 32u) * (width + 32u) * 3u) >> 1) + 32u;
    void* const allocation = Alloc_7fc5f5(bytes, 0);
    state->displayAllocation = allocation;
    // Native publishes the rounded address even when allocation returns null;
    // this optional display buffer does not turn success into a failure.
    state->displayAlignedAddress = AlignPlane(allocation);
}

int Vp6FrameDecoder::ConfigureFrameStorageIncoming(Vp6FrameStorage* self,
        unsigned pending, volatile unsigned* incoming) {
    if (pending != 0) Configure_7fbca3(self, 1, pending);
    DeriveFrameGeometry(self, incoming);
    BuildNeighborOffsets(self);
    auto* const state = static_cast<volatile Vp6FrameStorage*>(self);
    auto* const scaler = static_cast<Vp6ScalerStorage*>(state->scaler);
    Vp6ScalerStorage::ApplyGeometry(scaler, GeometryWords(self));
    if (ReserveFrameScratch(self) == 0) return 0;
    auto* const frame = reinterpret_cast<volatile ConfigureFrame*>(incoming);
    if (AllocateFramePlanes(self, frame->paddedFrameBytes) == 0) {
        ReleaseFrameScratch(self);
        return 0;
    }
    AllocateDisplayPlane(self);
    return 1;
}

int Vp6FrameDecoder::CreateStorageIncoming(volatile unsigned* incoming,
                                           Vp6FrameStorage* decoder) {
    auto* const frame = reinterpret_cast<volatile CreateFrame*>(incoming);
    auto* const holder = reinterpret_cast<volatile Word*>(frame->holderAddress);
    const unsigned width = frame->width;
    *holder = reinterpret_cast<unsigned>(decoder);
    static_cast<volatile Vp6FrameStorage*>(decoder)->requestedWidth = width;
    Vp6FrameStorage* current = HeldDecoder(holder);
    const unsigned height = frame->height;
    static_cast<volatile Vp6FrameStorage*>(current)->requestedHeight = height;
    static_cast<volatile Vp6FrameStorage*>(HeldDecoder(holder))->displayWidth = width;
    static_cast<volatile Vp6FrameStorage*>(HeldDecoder(holder))->displayHeight = height;
    static_cast<volatile Vp6FrameStorage*>(HeldDecoder(holder))->geometry.width = width;
    static_cast<volatile Vp6FrameStorage*>(HeldDecoder(holder))->geometry.height = height;
    current = HeldDecoder(holder);
    Vp6ScalerStorage* const scaler = CreateScaler(GeometryWords(current));
    static_cast<volatile Vp6FrameStorage*>(HeldDecoder(holder))->scaler = scaler;
    Vp6QuantizerState* const quantizer = CreateQuantizer();
    static_cast<volatile Vp6FrameStorage*>(HeldDecoder(holder))->quantizer =
        quantizer;
    current = HeldDecoder(holder);
    const unsigned allocationMode = *reinterpret_cast<volatile Word*>(NFS_AT(bss_009C6E00));
    static_cast<volatile Vp6FrameStorage*>(current)->allocationMode = allocationMode;
    if (ConfigureFrameStorage(HeldDecoder(holder)) == 0) {
        DestroyStorage(reinterpret_cast<Vp6FrameStorage**>(const_cast<Word*>(holder)));
        return 0;
    }
    current = HeldDecoder(holder);
    Vp6QuantizerState* const table = static_cast<volatile Vp6FrameStorage*>(current)->quantizer;
    const unsigned previousReset = static_cast<volatile Vp6QuantizerState*>(table)->resetState;
    static_cast<volatile Vp6QuantizerState*>(table)->resetState = previousReset & 0u;
    SetEights_7fe486(HeldDecoder(holder));
    return 1;
}

int Vp6FrameDecoder::AllocateFramePlanes(Vp6FrameStorage*, unsigned) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "push %%esi\n\t.cfi_offset 6,-12\n\tmov 8(%%ebp),%%esi\n\t"
        "push %%edi\n\t.cfi_offset 7,-16\n\tmov %%esp,%%eax\n\t"
        "sub $96,%%esp\n\tpush %%eax\n\tpush %%esi\n\tcall %P[body]\n\tadd $104,%%esp\n\t"
        "pop %%edi\n\t.cfi_restore 7\n\tpop %%esi\n\t.cfi_restore 6\n\t"
        "pop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        :: [body] "i"(&AllocateFramePlanesIncoming) : "memory", "cc");
}

int Vp6FrameDecoder::ConfigureFrameStorage(Vp6FrameStorage*) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tpush %%ecx\n\tpush %%ecx\n\t"
        "push %%ebx\n\t.cfi_offset 3,-20\n\tpush %%esi\n\t.cfi_offset 6,-24\n\t"
        "mov 8(%%ebp),%%esi\n\tmov 424(%%esi),%%eax\n\t"
        "push %%edi\n\t.cfi_offset 7,-28\n\tmov %%esp,%%edx\n\t"
        "sub $96,%%esp\n\tpush %%edx\n\tpush %%eax\n\tpush %%esi\n\t"
        "call %P[body]\n\tadd $108,%%esp\n\t"
        "pop %%edi\n\t.cfi_restore 7\n\tpop %%esi\n\t.cfi_restore 6\n\t"
        "pop %%ebx\n\t.cfi_restore 3\n\tleave\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        :: [body] "i"(&ConfigureFrameStorageIncoming) : "memory", "cc");
}

int Vp6FrameDecoder::CreateStorage(Vp6FrameStorage**, int, int) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "push %%esi\n\t.cfi_offset 6,-12\n\tcall %P[create]\n\t"
        "mov %%esp,%%edx\n\tsub $96,%%esp\n\tpush %%eax\n\tpush %%edx\n\t"
        "call %P[body]\n\tadd $104,%%esp\n\t"
        "pop %%esi\n\t.cfi_restore 6\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        :: [create] "i"(&Create_7fba80), [body] "i"(&CreateStorageIncoming) : "memory", "cc");
}
} // namespace nfs::video
NFS_BIND_CODE(0x007fe1ff, nfs::video::Vp6FrameDecoder::AllocateFramePlanes);
NFS_DIAGNOSTIC_CODE(0x007fe1ff, nfs::video::Vp6FrameDecoder::AllocateFramePlanes);
NFS_BIND_CODE(0x007fe2a1, nfs::video::Vp6FrameDecoder::ConfigureFrameStorage);
NFS_DIAGNOSTIC_CODE(0x007fe2a1, nfs::video::Vp6FrameDecoder::ConfigureFrameStorage);
NFS_BIND_CODE(0x007fbbe7, nfs::video::Vp6FrameDecoder::CreateStorage);
NFS_DIAGNOSTIC_CODE(0x007fbbe7, nfs::video::Vp6FrameDecoder::CreateStorage);
