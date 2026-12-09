#pragma once
#include <vector>
namespace nfs::world {
unsigned GetBlendColour(const unsigned char* colours, const float* weights, int count, unsigned char largestAlpha);
unsigned ScaleColours(unsigned first, unsigned second);
unsigned RemapColour(unsigned colour, const void* samples);
}
namespace nfs::car {
struct SkinLayerPixels {
    bool enabled, colourised;
    const unsigned* pixels;
    const unsigned char* mask;
    unsigned colours[4];
};
struct SkinMarkerTable {
    bool initialized;
    std::vector<int> positions[4];
};
void RepaintSkinPixels(unsigned* pixels, int count, unsigned ground, unsigned (&keys)[4],
                       SkinLayerPixels* layers, int layerCount, SkinMarkerTable& markers);
}
