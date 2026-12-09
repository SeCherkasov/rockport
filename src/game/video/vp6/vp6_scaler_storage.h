#pragma once
#include <cstddef>

namespace nfs::video {
// The decoder owns this complete C8-byte allocation through its scaler slot.
// Buffer ownership fields are distinct from the copied fourteen-word header.
struct __attribute__((may_alias)) Vp6ScalerStorage {
    unsigned char unknown_00[0x24];
    unsigned macroblockAddresses[3];
    unsigned unknown_30;
    unsigned firstTableAddress;
    unsigned unknown_38;
    unsigned secondTableAddress;
    unsigned geometryHeader[14];
    unsigned lumaOffset;
    unsigned firstChromaOffset;
    unsigned secondChromaOffset;
    unsigned lumaBlockCount;
    unsigned chromaBlockCount;
    unsigned combinedBlockCount;
    unsigned blockColumns;
    unsigned blockRows;
    unsigned planePitch;
    unsigned chromaPitch;
    void* tableAllocations[2];
    void* macroblockAllocations[3];
    unsigned horizontalMargin;
    void* frameAllocation;
    unsigned frameAddress;
    unsigned unknown_c0;
    unsigned initialized;

    // Copies the borrowed fourteen-word header forward, then publishes
    // derived block counts and offsets into the owned planar frame.
    static Vp6ScalerStorage* ApplyGeometry(Vp6ScalerStorage*, const unsigned*)
        __attribute__((naked, noipa));
private:
    static Vp6ScalerStorage* DeriveGeometry(Vp6ScalerStorage*, const unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
};
static_assert(offsetof(Vp6ScalerStorage, macroblockAddresses) == 0x24);
static_assert(offsetof(Vp6ScalerStorage, firstTableAddress) == 0x34);
static_assert(offsetof(Vp6ScalerStorage, secondTableAddress) == 0x3c);
static_assert(offsetof(Vp6ScalerStorage, geometryHeader) == 0x40);
static_assert(offsetof(Vp6ScalerStorage, lumaOffset) == 0x78);
static_assert(offsetof(Vp6ScalerStorage, firstChromaOffset) == 0x7c);
static_assert(offsetof(Vp6ScalerStorage, secondChromaOffset) == 0x80);
static_assert(offsetof(Vp6ScalerStorage, lumaBlockCount) == 0x84);
static_assert(offsetof(Vp6ScalerStorage, chromaBlockCount) == 0x88);
static_assert(offsetof(Vp6ScalerStorage, blockColumns) == 0x90);
static_assert(offsetof(Vp6ScalerStorage, blockRows) == 0x94);
static_assert(offsetof(Vp6ScalerStorage, chromaPitch) == 0x9c);
static_assert(offsetof(Vp6ScalerStorage, combinedBlockCount) == 0x8c);
static_assert(offsetof(Vp6ScalerStorage, planePitch) == 0x98);
static_assert(offsetof(Vp6ScalerStorage, tableAllocations) == 0xa0);
static_assert(offsetof(Vp6ScalerStorage, macroblockAllocations) == 0xa8);
static_assert(offsetof(Vp6ScalerStorage, horizontalMargin) == 0xb4);
static_assert(offsetof(Vp6ScalerStorage, frameAllocation) == 0xb8);
static_assert(offsetof(Vp6ScalerStorage, frameAddress) == 0xbc);
static_assert(offsetof(Vp6ScalerStorage, initialized) == 0xc4);
static_assert(sizeof(Vp6ScalerStorage) == 0xc8);
} // namespace nfs::video
