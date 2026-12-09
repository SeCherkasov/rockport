#pragma once
#include "game/car/render/skin_layer_colours.h"
#include <cstdint>
#include <span>
namespace nfs::car {
struct SkinPaletteQuantizer;
struct IndexedSkinImage {
    unsigned char* pixels;
    unsigned* palette;
    std::int16_t width, height;
};
struct IndexedSkinLayer {
    bool enabled, colourised;
    const unsigned char* pixels;
    const unsigned* palette;
    const unsigned char* mask;
    const unsigned* maskPalette;
    int paletteCount;
    unsigned colours[4];
};
struct IndexedSkinSpot { std::int16_t column, row; };
struct IndexedSkinWorkspace {
    // Each borrowed buffer has the original 0x30000-byte capacity.
    IndexedSkinSpot* spots;
    unsigned* blends;
};
void ComposeIndexedSkinPixels(IndexedSkinImage&, unsigned ground, const unsigned (&keys)[4],
    std::span<const IndexedSkinLayer>, SkinMarkerTable&, IndexedSkinWorkspace&, SkinPaletteQuantizer&);
void BlendIndexedWheelPixels(IndexedSkinImage& destination,const unsigned char* source,
    const unsigned* sourcePalette,const unsigned char* mask,const unsigned* maskPalette,unsigned colour);
void BlendTrueColourWheelPixels(unsigned* destination,const unsigned* source,const unsigned* mask,
    int count,unsigned colour);
} // namespace nfs::car
namespace nfs::car {
struct IndexedSkinTarget { void* owner; unsigned char format; };
struct IndexedSkinServices {
    virtual IndexedSkinImage Lock(void* owner)=0;
    virtual void Unlock(void* owner)=0;
    // Implements the live heap/streaming policy and reserves the two original
    // 0x30000-byte buffers. A false result follows the original unlock/failure.
    virtual bool Reserve(IndexedSkinWorkspace&)=0;
    virtual void Release(IndexedSkinWorkspace&)=0;
};
bool ComposeIndexedSkin(IndexedSkinTarget*,unsigned ground,const unsigned (&keys)[4],
    std::span<const IndexedSkinLayer>,SkinMarkerTable&,IndexedSkinServices&,SkinPaletteQuantizer&);
}
