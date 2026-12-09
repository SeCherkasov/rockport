#include "game/video/vp6/vp6_frame_decoder.h"
#include "game/video/vp6/vp6_frame_storage.h"
#include "game/video/vp6/vp6_scan_order.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"

namespace nfs::video {
namespace detail {
const Vp6ScanOrderCatalog vp6ScanOrderCatalog{{
     0,  1,  8, 16,  9,  2,  3, 10,
    17, 24, 32, 25, 18, 11,  4,  5,
    12, 19, 26, 33, 40, 48, 41, 34,
    27, 20, 13,  6,  7, 14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36,
    29, 22, 15, 23, 30, 37, 44, 51,
    58, 59, 52, 45, 38, 31, 39, 46,
    53, 60, 61, 54, 47, 55, 62, 63,

     0,  1,  2,  3,  4,  5,  6,  7,
     8,  9, 10, 11, 12, 13, 14, 15,
    16, 17, 18, 19, 20, 21, 22, 23,
    24, 25, 26, 27, 28, 29, 30, 31,
    32, 33, 34, 35, 36, 37, 38, 39,
    40, 41, 42, 43, 44, 45, 46, 47,
    48, 49, 50, 51, 52, 53, 54, 55,
    56, 57, 58, 59, 60, 61, 62, 63,

     0,  1,  5,  6, 14, 15, 27, 28,
     2,  4,  7, 13, 16, 26, 29, 42,
     3,  8, 12, 17, 25, 30, 41, 43,
     9, 11, 18, 24, 31, 40, 44, 53,
    10, 19, 23, 32, 39, 45, 52, 54,
    20, 22, 33, 38, 46, 51, 55, 60,
    21, 34, 37, 47, 50, 56, 59, 61,
    35, 36, 48, 49, 57, 58, 62, 63,
}};
}  // namespace detail

namespace {
using Word = unsigned __attribute__((may_alias));
using Half = unsigned short __attribute__((may_alias));
// Address arithmetic wraps as the native 32-bit indexed operands do. In
// particular an inverse-order byte is not restricted to a C++ array bound.
unsigned Address(const void* base, unsigned offset) {
    return reinterpret_cast<unsigned>(base) + offset;
}
unsigned short ScaleWord(unsigned table, unsigned quality, unsigned stride) {
    return *reinterpret_cast<const volatile Half*>(table + quality * stride);
}
void StoreScale(unsigned destination, unsigned index, unsigned short value) {
    *reinterpret_cast<volatile Half*>(destination + index * 2u) = value;
}
} // namespace

unsigned Vp6FrameDecoder::BuildQuantizerIndexBody(Vp6QuantizerState* self) {
    auto* const state = static_cast<volatile Vp6QuantizerState*>(self);
    const auto& catalog = ScanOrderCatalog();
    state->forwardOrder = catalog.Forward();
    const auto* const order = static_cast<const volatile Word*>(catalog.ZigZag());
    for (unsigned index = 0; index != Vp6ScanOrderCatalog::BlockSize; ++index) {
        const unsigned destination = order[index];
        *reinterpret_cast<volatile unsigned char*>(
            Address(self, offsetof(Vp6QuantizerState, inverseOrder)) + destination) =
                static_cast<unsigned char>(index);
    }
    return 64;
}

void Vp6FrameDecoder::FillQuantizerScalesBody(Vp6QuantizerState* self,
                                            volatile unsigned* result) {
    auto* const state = static_cast<volatile Vp6QuantizerState*>(self);
    for (unsigned index = 1; index != 64; ++index) {
        const unsigned quality = state->quality;
        const unsigned short source = ScaleWord(NFS_AT_INT(rdata_008C38B8), quality, 4);
        const unsigned destinationIndex = state->inverseOrder[index];
        const unsigned destination = reinterpret_cast<unsigned>(state->lumaScales);
        StoreScale(destination, destinationIndex, static_cast<unsigned short>(source << 2));
    }
    const unsigned lumaQuality = state->quality;
    const unsigned short lumaDc = ScaleWord(NFS_AT_INT(rdata_008C3EB8), lumaQuality, 2);
    const unsigned lumaDestination = reinterpret_cast<unsigned>(state->lumaScales);
    StoreScale(lumaDestination, 0, static_cast<unsigned short>(lumaDc << 2));

    unsigned lastProduct = 0;
    for (unsigned index = 1; index != 64; ++index) {
        const unsigned quality = state->quality;
        const unsigned short source = ScaleWord(NFS_AT_INT(rdata_008C39B8), quality, 4);
        const unsigned destinationIndex = state->inverseOrder[index];
        const unsigned destination = reinterpret_cast<unsigned>(state->chromaScales);
        const unsigned short product = static_cast<unsigned short>(source << 2);
        lastProduct = (quality & 0xffff0000u) | product;
        StoreScale(destination, destinationIndex, product);
    }
    const unsigned chromaQuality = state->quality;
    const unsigned short chromaDc = ScaleWord(NFS_AT_INT(rdata_008C3F38), chromaQuality, 2);
    const unsigned chromaDestination = reinterpret_cast<unsigned>(state->chromaScales);
    // Native final ECX retains the upper half of the fresh quality word while
    // MOV CX / SHL CX replace only its low half. Final EDX is the last loop DX.
    result[0] = chromaDestination;
    result[1] = (chromaQuality & 0xffff0000u) | static_cast<unsigned short>(chromaDc << 2);
    result[2] = lastProduct;
}

unsigned Vp6FrameDecoder::BuildQuantizerIndex(Vp6QuantizerState*) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tmov 8(%%ebp),%%ecx\n\t"
        "sub $96,%%esp\n\tpush %%ecx\n\tcall %P[body]\n\tadd $100,%%esp\n\t"
        "pop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [body] "i" (&Vp6FrameDecoder::BuildQuantizerIndexBody) : "memory");
}

unsigned Vp6FrameDecoder::FillQuantizerScales(Vp6QuantizerState*, unsigned) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tmov 8(%%ebp),%%eax\n\t"
        "push %%esi\n\t.cfi_offset 6,-12\n\tpush %%edi\n\t.cfi_offset 7,-16\n\t"
        "sub $96,%%esp\n\tmov %%esp,%%edx\n\tpush %%edx\n\tpush %%eax\n\t"
        "call %P[body]\n\tadd $8,%%esp\n\t"
        "mov (%%esp),%%eax\n\tmov 4(%%esp),%%ecx\n\tmov 8(%%esp),%%edx\n\tadd $96,%%esp\n\t"
        "pop %%edi\n\t.cfi_restore 7\n\tmov %%cx,(%%eax)\n\t"
        "pop %%esi\n\t.cfi_restore 6\n\tpop %%ebp\n\t.cfi_restore 5\n\t"
        ".cfi_def_cfa 4,4\n\tret"
        : : [body] "i" (&Vp6FrameDecoder::FillQuantizerScalesBody) : "memory");
}
} // namespace nfs::video

NFS_BIND_CODE(0x007fd03b, nfs::video::Vp6FrameDecoder::BuildQuantizerIndex);
NFS_DIAGNOSTIC_CODE(0x007fd03b, nfs::video::Vp6FrameDecoder::BuildQuantizerIndex);
NFS_BIND_CODE(0x007fd063, nfs::video::Vp6FrameDecoder::FillQuantizerScales);
NFS_DIAGNOSTIC_CODE(0x007fd063, nfs::video::Vp6FrameDecoder::FillQuantizerScales);
