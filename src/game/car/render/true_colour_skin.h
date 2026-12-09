#pragma once
#include "game/car/render/skin_layer_colours.h"
namespace nfs::car {
struct TrueColourSkin {
    void* texture;
    short width, height;
    unsigned char bitsPerPixel;
    unsigned ground;
    unsigned keys[4];
    SkinLayerPixels* layers;
    int layerCount;
};
int ComposeTrueColourSkin(TrueColourSkin&, SkinMarkerTable&);
}
